#pragma once
// Source replacement for upstream TETweetProtocol and session configuration hooks.
// No upstream binary is loaded by this implementation.
#import "LoginResponse.h"
#import "WebSessionStore.h"
#import "MediaPost.h"
static NSDictionary *TEStandalonePreferences(void){
#ifdef TE_STANDALONE_TEST_PREFERENCES
 return @{};
#else
 static NSDictionary *preferences;static dispatch_once_t once;
 dispatch_once(&once,^{preferences=[[NSDictionary dictionaryWithContentsOfFile:@"/var/mobile/Library/Preferences/com.himais0giiiin.twenabler.plist"]copy]?:@{};});return preferences;
#endif
}
@class TETweetProtocol;
@interface TEStandaloneProtocolReference:NSObject
@property(nonatomic,weak) TETweetProtocol *owner;
@end
@implementation TEStandaloneProtocolReference
@end
@interface TETweetProtocol:NSURLProtocol <NSURLSessionTaskDelegate>
@property(nonatomic,strong) NSURLSession *transport;
@property(nonatomic,strong) NSURLSessionDataTask *task;
@property(nonatomic,strong) NSRecursiveLock *delivery;
@property(nonatomic,strong) TEStandalonePlan *plan;
@property(nonatomic,strong) NSDictionary *loginSession,*activeSession;
@property(nonatomic,assign) BOOL stopped,finished,started,resolvingName;
- (void)te_deliverJSON:(id)object status:(NSInteger)status;
- (NSDictionary *)te_loadSession;
- (OSStatus)te_saveSession:(NSDictionary *)session account:(NSString *)account;
- (void)te_refreshSession:(NSURLResponse *)response;
- (void)te_startPlan:(NSURLRequest *)request session:(NSDictionary *)session;
- (void)te_startMediaPost:(NSDictionary *)session;
- (void)te_send:(NSURLRequest *)request completion:(void (^)(NSData *,NSURLResponse *,NSError *))completion;
@end
@implementation TETweetProtocol
+ (BOOL)canInitWithRequest:(NSURLRequest *)request {
 if(!TEStandaloneTarget(request)||[[request valueForHTTPHeaderField:@"X-TweetEnabler-Internal"]isEqual:@"1"])return NO;
 id enabled=TEStandalonePreferences()[@"enabled"];if([enabled respondsToSelector:@selector(boolValue)]&&![enabled boolValue])return NO;
 return TELegacyClassify(request,NULL)==TELegacyLogin||TEStandaloneAccount(request)!=nil;
}
+ (NSURLRequest *)canonicalRequestForRequest:(NSURLRequest *)request{return request;}
// Upstream 0x6c84 persists a rotated ct0 from passthrough responses.
- (void)te_refreshSession:(NSURLResponse *)response {
 NSString *csrf=TEStandaloneResponseCSRF((id)response),*account=TEStandaloneAccount(self.request);
 if(!csrf||!account||!self.activeSession)return;
 NSDictionary *current=[self te_loadSession];
 if(![current[@"auth_token"]isEqual:self.activeSession[@"auth_token"]]||[current[@"ct0"]isEqual:csrf])return;
 NSMutableDictionary *updated=[current mutableCopy];updated[@"ct0"]=csrf;OSStatus status=[self te_saveSession:updated account:account];
 if(status==errSecSuccess)self.activeSession=updated;
 Log([NSString stringWithFormat:@"standalone-session csrf_refresh status=%d",(int)status]);
}
- (void)te_finishData:(NSData *)data response:(NSURLResponse *)response error:(NSError *)error {
 [self.delivery lock];if(self.stopped||self.finished){[self.delivery unlock];return;}self.finished=YES;if(!error)[self te_refreshSession:response];
 Log([NSString stringWithFormat:@"standalone-result op=%@ status=%ld bytes=%lu transport=%ld",self.plan.operation?:@"Login",(long)([response isKindOfClass:NSHTTPURLResponse.class]?[(NSHTTPURLResponse *)response statusCode]:0),(unsigned long)data.length,(long)error.code]);
 if(error)[self.client URLProtocol:self didFailWithError:error];
 else {
  NSHTTPURLResponse *http=[response isKindOfClass:NSHTTPURLResponse.class]?(id)response:nil;NSMutableDictionary *headers=[http.allHeaderFields mutableCopy]?:[NSMutableDictionary new];
  for(id key in [headers.allKeys copy])if([@[@"content-encoding",@"content-length",@"transfer-encoding",@"set-cookie"]containsObject:[key description].lowercaseString])[headers removeObjectForKey:key];
  headers[@"Content-Length"]=[NSString stringWithFormat:@"%lu",(unsigned long)data.length];
  NSHTTPURLResponse *out=[[NSHTTPURLResponse alloc]initWithURL:self.request.URL statusCode:http?http.statusCode:200 HTTPVersion:@"HTTP/1.1" headerFields:headers];
  [self.client URLProtocol:self didReceiveResponse:out cacheStoragePolicy:NSURLCacheStorageNotAllowed];
  if(!self.stopped&&data.length)[self.client URLProtocol:self didLoadData:data];if(!self.stopped)[self.client URLProtocolDidFinishLoading:self];
 }
 [self.delivery unlock];[self.transport finishTasksAndInvalidate];
}
- (void)te_deliverJSON:(id)object status:(NSInteger)status {
 NSData *data=object?[NSJSONSerialization dataWithJSONObject:object options:0 error:NULL]:NSData.data;
 if(!data){[self te_finishData:nil response:nil error:[NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorCannotDecodeContentData userInfo:nil]];return;}
 NSHTTPURLResponse *response=[[NSHTTPURLResponse alloc]initWithURL:self.request.URL statusCode:status HTTPVersion:@"HTTP/1.1" headerFields:@{@"Content-Type":@"application/json;charset=utf-8"}];
 [self te_finishData:data response:response error:nil];
}
- (void)te_failStatus:(NSInteger)status message:(NSString *)message {[self te_deliverJSON:@{@"errors":@[@{@"code":@(status==401?32:131),@"message":message}]}status:status];}
- (void)te_send:(NSURLRequest *)request completion:(void (^)(NSData *,NSURLResponse *,NSError *))completion {
 [self.delivery lock];if(self.stopped||self.finished){[self.delivery unlock];return;}
 NSURL *file=[NSURLProtocol propertyForKey:TEStandaloneOriginalFileKey inRequest:request];
 if([file isKindOfClass:NSURL.class]&&file.isFileURL)self.task=[self.transport uploadTaskWithRequest:request fromFile:file completionHandler:completion];else self.task=[self.transport dataTaskWithRequest:request completionHandler:completion];[self.task resume];[self.delivery unlock];
}
- (NSDictionary *)te_loadSession {return TEWebSessionLoad(TEStandaloneAccount(self.request));}
- (OSStatus)te_saveSession:(NSDictionary *)session account:(NSString *)account {return TEWebSessionSave(account,session);}
- (void)te_verifyLogin {
 NSMutableDictionary *session=[self.loginSession mutableCopy];NSMutableURLRequest *viewer=TEStandaloneGraphQLRequest(self.request,@"Viewer",@{@"withCommunitiesMemberships":@NO},TEStandalonePreferences(),session,NO);
 if(!viewer){[self te_failStatus:401 message:@"ログイン情報を確認してください。"];return;}
 TEStandaloneProtocolReference *reference=[TEStandaloneProtocolReference new];reference.owner=self;
 [self te_send:viewer completion:^(NSData *data,NSURLResponse *response,NSError *error){
  TETweetProtocol *owner=reference.owner;if(!owner)return;[owner.delivery lock];if(owner.stopped||owner.finished){[owner.delivery unlock];return;}
  if(error){[owner te_finishData:nil response:response error:error];[owner.delivery unlock];return;}
  NSInteger status=[response isKindOfClass:NSHTTPURLResponse.class]?[(NSHTTPURLResponse *)response statusCode]:502;
  id object=data.length?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;NSDictionary *identity=status==200?TEStandaloneLoginIdentity(object):nil;
  if(identity){NSString *csrf=TEStandaloneResponseCSRF((id)response);if(csrf)session[@"ct0"]=csrf;OSStatus saved=[owner te_saveSession:session account:identity[@"user_id"]];if(saved==errSecSuccess){[owner te_saveSession:session account:@"default"];
#ifndef TE_TEST_BUILD
   TEWebSessionShareAll();
#endif
   [owner te_deliverJSON:identity status:200];}else [owner te_failStatus:500 message:@"ログイン情報を端末に保存できませんでした。"];}
  else if(TEStandaloneDictionary(object)&&[object[@"errors"]isKindOfClass:NSArray.class]&&[object[@"errors"]count])[owner te_deliverJSON:object status:status>=400?status:401];
  else [owner te_failStatus:status>=400?status:502 message:@"ログイン応答からアカウント情報を取得できませんでした。"];
  [owner.delivery unlock];
 }];
}
- (void)te_startLogin {
 NSDictionary *parameters=TEStandaloneParameters(self.request);NSDictionary *input=TEWebSessionInput(parameters[@"x_auth_password"]);
 if(!input){[self te_failStatus:401 message:@"ブラウザーのx.comのauth_tokenをパスワード欄へ入力してください。"];return;}
 self.loginSession=input;if([input[@"ct0"]length]>=16){[self te_verifyLogin];return;}
 NSMutableURLRequest *bootstrap=[NSMutableURLRequest requestWithURL:[NSURL URLWithString:@"https://x.com/i/api/1.1/account/settings.json"] cachePolicy:NSURLRequestReloadIgnoringLocalCacheData timeoutInterval:self.request.timeoutInterval];
 bootstrap.HTTPShouldHandleCookies=NO;[bootstrap setValue:@"1" forHTTPHeaderField:@"X-TweetEnabler-Internal"];[bootstrap setValue:TEStandaloneWebBearer forHTTPHeaderField:@"Authorization"];[bootstrap setValue:[@"auth_token="stringByAppendingString:input[@"auth_token"]]forHTTPHeaderField:@"Cookie"];
 [bootstrap setValue:@"https://x.com" forHTTPHeaderField:@"Origin"];[bootstrap setValue:@"https://x.com/" forHTTPHeaderField:@"Referer"];
 TEStandaloneProtocolReference *reference=[TEStandaloneProtocolReference new];reference.owner=self;
 [self te_send:bootstrap completion:^(NSData *data,NSURLResponse *response,NSError *error){
  TETweetProtocol *owner=reference.owner;if(!owner)return;[owner.delivery lock];if(owner.stopped||owner.finished){[owner.delivery unlock];return;}
  if(error){[owner te_finishData:nil response:response error:error];[owner.delivery unlock];return;}
  NSString *csrf=TEStandaloneResponseCSRF((id)response);
  if(!csrf){unsigned char bytes[16];if(SecRandomCopyBytes(kSecRandomDefault,sizeof(bytes),bytes)!=errSecSuccess){[owner te_failStatus:500 message:@"接続の準備に失敗しました。"];[owner.delivery unlock];return;}NSMutableString *random=[NSMutableString new];for(NSUInteger i=0;i<sizeof(bytes);i++)[random appendFormat:@"%02x",bytes[i]];csrf=random;}
  NSMutableDictionary *prepared=[owner.loginSession mutableCopy];prepared[@"ct0"]=csrf;owner.loginSession=prepared;[owner te_verifyLogin];[owner.delivery unlock];
 }];
}
- (instancetype)initWithRequest:(NSURLRequest *)request cachedResponse:(NSCachedURLResponse *)cachedResponse client:(id<NSURLProtocolClient>)client {if((self=[super initWithRequest:request cachedResponse:cachedResponse client:client]))_delivery=[NSRecursiveLock new];return self;}
- (void)startLoading {
 [self.delivery lock];if(self.stopped||self.finished||self.started){[self.delivery unlock];return;}self.started=YES;
 NSURLSessionConfiguration *configuration=[NSURLSessionConfiguration ephemeralSessionConfiguration];configuration.HTTPCookieStorage=nil;configuration.URLCredentialStorage=nil;configuration.HTTPShouldSetCookies=NO;configuration.HTTPAdditionalHeaders=@{@"X-TweetEnabler-Internal":@"1"};configuration.timeoutIntervalForRequest=self.request.timeoutInterval;
 self.transport=[NSURLSession sessionWithConfiguration:configuration delegate:self delegateQueue:nil];
 if(TELegacyClassify(self.request,NULL)==TELegacyLogin){[self te_startLogin];[self.delivery unlock];return;}
 NSDictionary *session=[self te_loadSession];self.activeSession=[session copy];
 if(TEMediaPostRequest(self.request)){[self te_startMediaPost:session];[self.delivery unlock];return;}
 NSString *name=TEStandaloneTimelineScreenName(self.request);
 if(!name){[self te_startPlan:self.request session:session];[self.delivery unlock];return;}
 NSMutableURLRequest *lookup=TEStandaloneGraphQLRequest(self.request,@"UserByScreenName",@{@"screen_name":name,@"withGrokTranslatedBio":@NO},TEStandalonePreferences(),session,NO);
 if(!lookup){[self te_failStatus:401 message:@"ログイン情報を確認してください。"];[self.delivery unlock];return;}
 TEStandaloneProtocolReference *reference=[TEStandaloneProtocolReference new];reference.owner=self;
 self.resolvingName=YES;[self te_send:lookup completion:^(NSData *data,NSURLResponse *response,NSError *error){
  TETweetProtocol *owner=reference.owner;if(!owner)return;[owner.delivery lock];if(owner.stopped||owner.finished||!owner.resolvingName){[owner.delivery unlock];return;}owner.resolvingName=NO;
  NSInteger status=[response isKindOfClass:NSHTTPURLResponse.class]?[(NSHTTPURLResponse *)response statusCode]:0;
  if(error||status<200||status>=300){[owner te_finishData:data response:response error:error];[owner.delivery unlock];return;}
  [owner te_refreshSession:response];
  id json=data.length?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;NSDictionary *user=TEListLegacyUser(TEStandaloneFirst(TEStandaloneAt(json,@"data"),@[@"user.result",@"user_results.result"]));NSString *uid=user[@"id_str"];
  if(!TEStandaloneIdentifier(uid)){[owner te_failStatus:502 message:@"アカウント情報を取得できませんでした。"];[owner.delivery unlock];return;}
  NSMutableURLRequest *resolved=[owner.request mutableCopy];NSURLComponents *url=[NSURLComponents componentsWithURL:resolved.URL resolvingAgainstBaseURL:NO];NSMutableArray *query=[NSMutableArray new];for(NSURLQueryItem *item in url.queryItems)if(![item.name isEqual:@"screen_name"])[query addObject:item];[query addObject:[NSURLQueryItem queryItemWithName:@"user_id" value:uid]];url.queryItems=query;resolved.URL=url.URL;
  [owner te_startPlan:resolved session:owner.activeSession?:session];[owner.delivery unlock];
 }];
 [self.delivery unlock];
}
- (void)te_startMediaPost:(NSDictionary *)session {
 if(!session){[self te_failStatus:401 message:@"ログイン情報を確認してください。"];return;}
 NSDictionary *parts=TEMediaPostParts(TEMediaPostBody(self.request),[self.request valueForHTTPHeaderField:@"Content-Type"]);NSData *image=parts[@"media[]"]?:parts[@"media"];
 if(!image.length){[self te_failStatus:400 message:@"画像を読み取れませんでした。"];return;}
 NSString *type=TEMediaPostImageType(image);Log([NSString stringWithFormat:@"media-post bytes=%lu type=%@",(unsigned long)image.length,type]);
 TEStandaloneProtocolReference *reference=[TEStandaloneProtocolReference new];reference.owner=self;
 [self te_uploadStep:TEMediaPostUpload(@{@"command":@"INIT",@"total_bytes":@(image.length),@"media_type":type,@"media_category":[type isEqual:@"image/gif"]?@"tweet_gif":@"tweet_image"},nil,session) name:@"INIT" then:^(NSDictionary *json){
  NSString *mediaID=json[@"media_id_string"];if(!TEStandaloneIdentifier(mediaID)){[reference.owner te_failStatus:502 message:@"画像を送信できませんでした。"];return;}
  [reference.owner te_appendImage:image segment:0 parts:parts mediaID:mediaID session:session];
 }];
}
- (void)te_appendImage:(NSData *)image segment:(NSUInteger)segment parts:(NSDictionary *)parts mediaID:(NSString *)mediaID session:(NSDictionary *)session {
 const NSUInteger chunk=512*1024;NSUInteger offset=segment*chunk;TEStandaloneProtocolReference *reference=[TEStandaloneProtocolReference new];reference.owner=self;
 if(offset<image.length){
  NSData *piece=[image subdataWithRange:NSMakeRange(offset,MIN(chunk,image.length-offset))];
  [self te_uploadStep:TEMediaPostUpload(@{@"command":@"APPEND",@"media_id":mediaID,@"segment_index":@(segment)},piece,session) name:@"APPEND" then:^(NSDictionary *json){[reference.owner te_appendImage:image segment:segment+1 parts:parts mediaID:mediaID session:session];}];return;
 }
 [self te_uploadStep:TEMediaPostUpload(@{@"command":@"FINALIZE",@"media_id":mediaID},nil,session) name:@"FINALIZE" then:^(NSDictionary *json){TETweetProtocol *owner=reference.owner;[owner te_startPlan:TEMediaPostUpdate(owner.request,parts,mediaID) session:session];}];
}
- (void)te_uploadStep:(NSURLRequest *)request name:(NSString *)name then:(void (^)(NSDictionary *))next {
 if(!request){[self te_failStatus:401 message:@"ログイン情報を確認してください。"];return;}
 TEStandaloneProtocolReference *reference=[TEStandaloneProtocolReference new];reference.owner=self;NSMutableArray *once=[NSMutableArray arrayWithObject:name];
 [self te_send:request completion:^(NSData *data,NSURLResponse *response,NSError *error){
  TETweetProtocol *owner=reference.owner;if(!owner)return;[owner.delivery lock];if(!once.count||owner.stopped||owner.finished){[owner.delivery unlock];return;}[once removeAllObjects];
  NSInteger status=[response isKindOfClass:NSHTTPURLResponse.class]?[(NSHTTPURLResponse *)response statusCode]:0;Log([NSString stringWithFormat:@"media-post step=%@ status=%ld transport=%ld",name,(long)status,(long)error.code]);
  if(error)[owner te_finishData:nil response:response error:error];
  else if(status<200||status>=300)[owner te_failStatus:status>=400?status:502 message:@"画像を送信できませんでした。"];
  else {id json=data.length?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;next(TEStandaloneDictionary(json)?:@{});}
  [owner.delivery unlock];
 }];
}
- (void)te_startPlan:(NSURLRequest *)request session:(NSDictionary *)session {
 [self.delivery lock];self.activeSession=[session copy];self.plan=TEStandaloneBuildPlan(request,TEStandalonePreferences(),session);
 if(!self.plan){[self te_failStatus:session?400:401 message:session?@"リクエストの形式を確認してください。":@"ログイン情報を確認してください。"];[self.delivery unlock];return;}
 TEStandaloneProtocolReference *reference=[TEStandaloneProtocolReference new];reference.owner=self;
 [self te_send:self.plan.request completion:^(NSData *data,NSURLResponse *response,NSError *error){
  TETweetProtocol *owner=reference.owner;if(!owner)return;[owner.delivery lock];if(owner.stopped||owner.finished){[owner.delivery unlock];return;}
  NSInteger status=[response isKindOfClass:NSHTTPURLResponse.class]?[(NSHTTPURLResponse *)response statusCode]:0;
  if(!error&&![owner.plan.operation isEqual:@"WebPassthrough"])[owner te_refreshSession:response];
  if(error||[owner.plan.operation isEqual:@"WebPassthrough"]||status<200||status>=300){[owner te_finishData:data response:response error:error];[owner.delivery unlock];return;}
  id object=data.length?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;
  id legacy=TEStandaloneLegacyResponse(object,owner.plan,TEListLegacyUser,TEListLegacyTweet);
  if(legacy){NSDictionary *objects=TEStandaloneDictionary(legacy)?TEStandaloneDictionary(legacy[@"globalObjects"]):nil;Log([NSString stringWithFormat:@"standalone-convert op=%@ tweets=%lu users=%lu array=%lu",owner.plan.operation,(unsigned long)[objects[@"tweets"]count],(unsigned long)[objects[@"users"]count],(unsigned long)([legacy isKindOfClass:NSArray.class]?[legacy count]:0)]);[owner te_deliverJSON:legacy status:status];}else [owner te_failStatus:502 message:@"取得したデータを旧画面向けに変換できませんでした。"];
  [owner.delivery unlock];
 }];
 [self.delivery unlock];
}
- (void)stopLoading {[self.delivery lock];self.stopped=YES;[self.task cancel];[self.transport invalidateAndCancel];[self.delivery unlock];}
- (void)URLSession:(NSURLSession *)session task:(NSURLSessionTask *)task willPerformHTTPRedirection:(NSHTTPURLResponse *)response newRequest:(NSURLRequest *)request completionHandler:(void (^)(NSURLRequest *))completionHandler {
 completionHandler([task.originalRequest.HTTPMethod isEqual:@"GET"]&&[request.HTTPMethod isEqual:@"GET"]&&TEStandaloneTarget(request)?request:nil);
}
@end
static NSURLSession *(*TEStandaloneOriginalSession)(id,SEL,NSURLSessionConfiguration *);
static NSURLSession *(*TEStandaloneOriginalSessionDelegate)(id,SEL,NSURLSessionConfiguration *,id,NSOperationQueue *);
static NSURLSessionConfiguration *TEStandaloneConfigure(NSURLSessionConfiguration *configuration){
 if([configuration.HTTPAdditionalHeaders[@"X-TweetEnabler-Internal"]isEqual:@"1"])return configuration;
 NSURLSessionConfiguration *copy=[configuration copy];NSMutableArray *classes=[NSMutableArray arrayWithObject:TETweetProtocol.class];for(Class cls in copy.protocolClasses)if(cls!=TETweetProtocol.class)[classes addObject:cls];copy.protocolClasses=classes;return copy;
}
static NSURLSession *TEStandaloneSession(id owner,SEL command,NSURLSessionConfiguration *configuration){return TEStandaloneOriginalSession(owner,command,TEStandaloneConfigure(configuration));}
static NSURLSession *TEStandaloneSessionDelegate(id owner,SEL command,NSURLSessionConfiguration *configuration,id delegate,NSOperationQueue *queue){return TEStandaloneOriginalSessionDelegate(owner,command,TEStandaloneConfigure(configuration),delegate,queue);}
static void TEStandaloneInstallProtocol(void){
 [NSURLProtocol registerClass:TETweetProtocol.class];Class meta=object_getClass(NSURLSession.class);
 MSHookMessageEx(meta,@selector(sessionWithConfiguration:),(IMP)TEStandaloneSession,(IMP *)&TEStandaloneOriginalSession);
 MSHookMessageEx(meta,@selector(sessionWithConfiguration:delegate:delegateQueue:),(IMP)TEStandaloneSessionDelegate,(IMP *)&TEStandaloneOriginalSessionDelegate);
}
