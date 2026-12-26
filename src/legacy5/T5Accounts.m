// Accounts on another server (TwitterBridge) inside Twitter 5.0.x.
// The app keeps an API root for each account (Sign In > gear > API root) and
// uses it for everything except media upload and streaming, whose addresses
// are fixed, and requests made without an account. This file fills those gaps.
// An account signed in with an auth_token always stays on Twitter, whatever
// API root it has. Only the app's own account settings are used.
// Manual reference counting, so the init hooks pass ownership through as is.
#import <Foundation/Foundation.h>
#import <objc/runtime.h>
#import <objc/message.h>
#include <unistd.h>
#import "../standalone/WebSessionInput.h"

void TE5AccountLog(NSString *line);

static id T5Get(id object,NSString *name){
 SEL selector=NSSelectorFromString(name);
 return [object respondsToSelector:selector]?((id(*)(id,SEL))objc_msgSend)(object,selector):nil;
}
// Scheme and host without a slash at the end. nil: Twitter, or not an address.
static NSString *T5Root(id text){
 if([text isKindOfClass:NSURL.class])text=[text absoluteString];
 if(![text isKindOfClass:NSString.class])return nil;
 text=[text stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
 while([text hasSuffix:@"/"])text=[text substringToIndex:[text length]-1];
 if(![text length])return nil;
 if([text rangeOfString:@"://"].location==NSNotFound)text=[@"https://" stringByAppendingString:text];
 NSURL *url=[NSURL URLWithString:text];NSString *scheme=url.scheme.lowercaseString,*host=url.host.lowercaseString;
 if(!([scheme isEqual:@"https"]||[scheme isEqual:@"http"])||!host.length)return nil;
 return [host isEqual:@"twitter.com"]||[host hasSuffix:@".twitter.com"]?nil:text;
}
static BOOL T5OnTwitter(id account){
 NSString *token=T5Get(account,@"oAuthToken");
 return token.length?[token hasSuffix:@"-TEWEBSESSION"]:TEWebSessionInput(T5Get(account,@"password"))!=nil;
}

static NSString *T5ActiveRoot;
static IMP T5OrigAPIInit;
static id T5APIInit(id self,SEL _cmd,id account,NSString *root,id block){
 if(account){
  if(T5OnTwitter(account))root=nil;
  if([account respondsToSelector:@selector(isActive)]&&((BOOL(*)(id,SEL))objc_msgSend)(account,@selector(isActive))){
   NSString *active=T5Root(root);
   @synchronized([NSURLProtocol class]){if(active!=T5ActiveRoot&&![active isEqual:T5ActiveRoot]){[T5ActiveRoot release];T5ActiveRoot=[active copy];}}
  }
 }else if(!root.length)@synchronized([NSURLProtocol class]){root=[[T5ActiveRoot retain]autorelease];} // trends and the like: the account in use
 return ((id(*)(id,SEL,id,id,id))T5OrigAPIInit)(self,_cmd,account,root,block);
}
static IMP T5OrigAccountInit;
static id T5AccountInit(id self,SEL _cmd,NSString *name,NSString *password,NSString *root,NSString *configuration){
 if(password.length&&TEWebSessionInput(password)){root=nil;configuration=nil;}
 return ((id(*)(id,SEL,id,id,id,id))T5OrigAccountInit)(self,_cmd,name,password,root,configuration);
}

static IMP T5OrigUploadRoot,T5OrigStreamRoot;
static id T5UploadRoot(id self,SEL _cmd){NSString *root=T5Root(T5Get(self,@"baseURL"));return root?[root stringByAppendingString:@"/1"]:((id(*)(id,SEL))T5OrigUploadRoot)(self,_cmd);}
static id T5StreamRoot(id self,SEL _cmd){NSString *root=T5Root(T5Get(self,@"baseURL"));return root?[root stringByAppendingString:@"/2"]:((id(*)(id,SEL))T5OrigStreamRoot)(self,_cmd);}

// Uploads in small pieces. The TLS 1.2 bridge used on iOS 6 can fail with
// NSURLErrorSecureConnectionFailed when a large body is written at once
// (measured: 150 KB and up; the same body in 16 KB pieces, 20 ms apart, passes).
enum {T5Piece=16384,T5PacedMinimum=65536};
static void T5PaceBody(NSMutableURLRequest *request,NSData *body){
 CFReadStreamRef input=NULL;CFWriteStreamRef output=NULL;
 if(body.length>=T5PacedMinimum)CFStreamCreateBoundPair(NULL,&input,&output,T5Piece);
 if(!input||!output){if(input)CFRelease(input);if(output)CFRelease(output);[request setHTTPBody:body];return;}
 [request setValue:[NSString stringWithFormat:@"%lu",(unsigned long)body.length] forHTTPHeaderField:@"Content-Length"];
 [request setHTTPBodyStream:(NSInputStream *)input];CFRelease(input);
 dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT,0),^{
  NSUInteger length=body.length,at=0; // the block keeps the body
  if(CFWriteStreamOpen(output))while(at<length){
   CFIndex sent=CFWriteStreamWrite(output,(const UInt8 *)body.bytes+at,(CFIndex)MIN((NSUInteger)T5Piece,length-at));
   if(sent<=0)break; // the request is gone
   at+=(NSUInteger)sent;usleep(20000);
  }
  CFWriteStreamClose(output);CFRelease(output);
 });
}
static IMP T5OrigURLRequest;
static id T5URLRequest(id self,SEL _cmd){
 NSURLRequest *request=((id(*)(id,SEL))T5OrigURLRequest)(self,_cmd);
 id account=T5Get(self,@"account");
 if(!account||![request isKindOfClass:NSURLRequest.class]||!T5Root(request.URL.host)||T5OnTwitter(account))return request;
 NSInputStream *stream=request.HTTPBodyStream;if(!stream)return request;
 NSMutableData *body=[NSMutableData data];uint8_t buffer[16384];NSInteger count;
 [stream open];while((count=[stream read:buffer maxLength:sizeof buffer])>0)[body appendBytes:buffer length:(NSUInteger)count];[stream close];
 if(count<0)TE5AccountLog(@"legacy5 upload body could not be read");
 NSMutableURLRequest *paced=[[request mutableCopy]autorelease];T5PaceBody(paced,body);
 TE5AccountLog([NSString stringWithFormat:@"legacy5 upload host=%@ path=%@ bytes=%lu",request.URL.host,request.URL.path,(unsigned long)body.length]);
 return paced;
}

static void T5HookMethod(NSString *cls,NSString *name,IMP hook,IMP *original){
 Method method=class_getInstanceMethod(NSClassFromString(cls),NSSelectorFromString(name));
 if(!method){TE5AccountLog([NSString stringWithFormat:@"legacy5 %@ %@ not found",cls,name]);return;}
 *original=method_getImplementation(method);method_setImplementation(method,hook);
}
void T5InstallAccounts(void){
 T5HookMethod(@"TwitterAPI",@"initWithAccount:apiRoot:responseBlock:",(IMP)T5APIInit,&T5OrigAPIInit);
 T5HookMethod(@"TwitterAPI",@"userStreamApiRoot",(IMP)T5StreamRoot,&T5OrigStreamRoot);
 T5HookMethod(@"TwitterAccount",@"initWithUsername:password:apiRoot:configurationURLString:",(IMP)T5AccountInit,&T5OrigAccountInit);
 T5HookMethod(@"ABHTTPRequest",@"urlRequest",(IMP)T5URLRequest,&T5OrigURLRequest);
 // After BlueTweety's helper, which gives every account the same upload address.
 dispatch_async(dispatch_get_main_queue(),^{T5HookMethod(@"TwitterAPI",@"uploadApiRoot",(IMP)T5UploadRoot,&T5OrigUploadRoot);});
}
