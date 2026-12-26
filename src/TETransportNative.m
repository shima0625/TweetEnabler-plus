// TweetEnabler+ source reconstruction and compatibility module. See LICENSE.
#import <Foundation/Foundation.h>
#ifndef TE_BUILD_VERSION
#define TE_BUILD_VERSION "0.3.7+shima.97"
#endif
#import <objc/runtime.h>
#import <substrate.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <pthread.h>
#include <stdlib.h>
#ifndef TE_DIAGNOSTIC_PROBES
#define TE_DIAGNOSTIC_PROBES 0
#endif
static NSString *const NativeBearer=@"Bearer AAAAAAAAAAAAAAAAAAAAAAj4AQAAAAAAPraK64zCZ9CSzdLesbE7LB%2Bw4uE%3DVJQREvQNCZJNiz3rHO7lOXlkVOQkzzdsgu6wWgcazdMUaGoUGm";
static NSString *const AppliedKey=@"TETransportFixApplied";
static NSString *LogPath;
static pthread_mutex_t LogLock=PTHREAD_MUTEX_INITIALIZER;
typedef void (^TECompletion)(NSData *,NSURLResponse *,NSError *);
static NSURLSessionDataTask *(*OrigDataCompletion)(NSURLSession *,SEL,NSURLRequest *,TECompletion);
static NSURLSessionDataTask *(*OrigData)(NSURLSession *,SEL,NSURLRequest *);
static NSURLSessionUploadTask *(*OrigUploadDataCompletion)(NSURLSession *,SEL,NSURLRequest *,NSData *,TECompletion);
static NSURLSessionUploadTask *(*OrigUploadFileCompletion)(NSURLSession *,SEL,NSURLRequest *,NSURL *,TECompletion);
static NSURLSessionUploadTask *(*OrigUploadData)(NSURLSession *,SEL,NSURLRequest *,NSData *);
static NSURLSessionUploadTask *(*OrigUploadFile)(NSURLSession *,SEL,NSURLRequest *,NSURL *);

#import "AsyncLog.h"
#import "RESTReadPolicy.h"
#import "RESTContracts.h"
#import "SearchDiagnostics.h"
#import "ClientHeaderFixture.h"
#import "NativeHeaderCore.h"
#import "HeaderBootstrapParser.h"
#import "ListCompat.h"
#import "FlatResultsCompat.h"
#ifndef TE_TEST_BUILD
#import "NativeHeaderBootstrap.h"
#endif
static BOOL SessionCookie(NSURLRequest *r){
 for(NSString *piece in [[r valueForHTTPHeaderField:@"Cookie"] componentsSeparatedByString:@";"]){
  NSString *part=[piece stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
  if([part hasPrefix:@"auth_token="]&&part.length>11)return YES;
 }return NO;
}
#import "CardsCompat.h"
#import "BookmarkDiagnostics.h"
#import "TranslationCompat.h"
#import "LivePipeline.h"
#import "PollCards.h"
#import "PollPosting.h"
#import "PollCAPIDiagnostics.h"
#import "QuoteDiagnostics.h"
// Explicit API boundaries. Only allowlisted card requests can bridge OAuth to
// an exact matching in-process session. Login and arbitrary hosts are untouched.
static NSString *RouteKind(NSURLRequest *r){
 if([NSURLProtocol propertyForKey:AppliedKey inRequest:r])return nil;
 if(![r.URL.scheme.lowercaseString isEqualToString:@"https"])return nil;
 if(![[r valueForHTTPHeaderField:@"X-TweetEnabler-Internal"] isEqualToString:@"1"]||!SessionCookie(r))return nil;
 NSString *host=r.URL.host.lowercaseString,*path=r.URL.path;
 if([@[@"x.com",@"api.x.com",@"api.twitter.com"] containsObject:host]){
  if([path hasPrefix:@"/i/api/graphql/"]||[path hasPrefix:@"/graphql/"]){
   // Keep the proven login-bootstrap response contract until tested separately.
   if([path hasSuffix:@"/Viewer"])return nil;
   return @"graphql";
  }
  if([path hasPrefix:@"/i/api/1.1/"]||[path hasPrefix:@"/1.1/"]){
   if([path containsString:@"/onboarding/"]||[path containsString:@"/oauth/"])return nil;
   return @"rest1";
  }
  if([path hasPrefix:@"/i/api/2/"]||[path hasPrefix:@"/2/"])return @"rest2";
 }
 if([@[@"upload.twitter.com",@"upload.x.com"] containsObject:host]&&([path hasPrefix:@"/i/media/"]||[path hasPrefix:@"/1.1/media/"]))return @"media";
 return nil;
}
static NSString *Operation(NSURLRequest *r,NSString *kind){
 if([kind isEqualToString:@"graphql"]){
  NSString *name=r.URL.path.lastPathComponent;
  NSCharacterSet *bad=[[NSCharacterSet characterSetWithCharactersInString:@"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_"] invertedSet];
  if(name.length<80&&[name rangeOfCharacterFromSet:bad].location==NSNotFound)return name;
  return @"GraphQL";
 }
 NSString *path=r.URL.path;
 if([kind isEqualToString:@"media"])return @"MediaUpload";
 if([path containsString:@"/dm/"])return @"DirectMessage";
 if([path containsString:@"/notifications/"])return @"NotificationsREST";
 if([path containsString:@"/friendships/"])return @"FriendshipREST";
 if([path containsString:@"/account/"])return @"AccountREST";
 if([path containsString:@"/users/"])return @"UsersREST";
 return [kind isEqualToString:@"rest2"]?@"REST2":@"REST1";
}
static NSURLRequest *NativeRequest(NSURLRequest *source,NSString **operation){
 if(operation)*operation=nil;
 if(![NSURLProtocol propertyForKey:AppliedKey inRequest:source]){NSURLRequest *translation=TETranslationRequest(source,operation);if(translation)return translation;}
 if(![NSURLProtocol propertyForKey:AppliedKey inRequest:source])source=TEAugmentPollPost(source);
 if(![NSURLProtocol propertyForKey:AppliedKey inRequest:source]){NSURLRequest *card=TECardRequest(source,operation);if(card)return card;NSURLRequest *stream=TEPipelineRequest(source,operation);if(stream)return stream;}
 NSString *kind=RouteKind(source);if(!kind)return source;
 if([kind isEqual:@"graphql"]&&[source.HTTPMethod isEqual:@"GET"]&&[source.URL.host isEqual:@"x.com"]&&[source.URL.path hasPrefix:@"/i/api/graphql/"]&&[@[@"HomeTimeline",@"HomeLatestTimeline"]containsObject:source.URL.path.lastPathComponent]){
  NSMutableURLRequest *web=[source mutableCopy];[web setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];[NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:web];if(operation)*operation=[source.URL.path.lastPathComponent stringByAppendingString:@"Web"];return web;
 }
 NSURLRequest *listRequest=TEListRequest(source,operation);if(listRequest)return listRequest;
 BOOL profileWeb=[kind isEqual:@"rest1"]&&[@[@"/i/api/1.1/account/update_profile.json",@"/1.1/account/update_profile.json"]containsObject:source.URL.path];
 BOOL settingsWeb=[kind isEqual:@"rest1"]&&[source.URL.path isEqual:@"/i/api/1.1/account/settings.json"];
 BOOL savedWeb=[kind isEqual:@"rest1"]&&[source.HTTPMethod isEqual:@"GET"]&&[@[@"/i/api/1.1/saved_searches/list.json",@"/1.1/saved_searches/list.json"]containsObject:source.URL.path];
 BOOL contractWeb=[kind isEqual:@"rest1"]&&TEClientHeaderReady()&&TEUseWebRESTContract(source.URL.path,source.HTTPMethod);
 BOOL auditedWeb=contractWeb&&[source.HTTPMethod isEqual:@"GET"]&&TEHasVerifiedRESTRead(source.URL.path);
 BOOL guideWeb=[kind isEqual:@"rest2"]&&[source.URL.path isEqual:@"/i/api/2/guide.json"];
 if((profileWeb||settingsWeb||savedWeb||guideWeb||contractWeb)&&[source.URL.host isEqual:@"x.com"]){
  NSMutableURLRequest *prepared=(profileWeb||settingsWeb||savedWeb||contractWeb)?TESignedAccountAPIRequest(source):nil;
  if(operation){
   if(guideWeb)*operation=@"GuideWeb";
   else if(auditedWeb)*operation=prepared?@"VerifiedRESTClientWeb":@"VerifiedRESTWeb";
   else if(savedWeb)*operation=prepared?@"SavedSearchesClientWeb":@"SavedSearchesWeb";
   else if(settingsWeb)*operation=prepared?@"AccountSettingsClientWeb":@"AccountSettingsWeb";
   else if(contractWeb&&!profileWeb)*operation=prepared?@"RESTContractClientWeb":@"RESTContractWeb";
   else *operation=prepared?@"ProfileUpdateClientWeb":@"ProfileUpdateWeb";
  }
  NSMutableURLRequest *web=prepared?:[source mutableCopy];[web setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];[NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:web];return web;
 }
 NSURLComponents *u=[NSURLComponents componentsWithURL:source.URL resolvingAgainstBaseURL:NO];if(!u)return source;
 if([kind isEqualToString:@"media"]){
  u.host=@"upload.x.com";
  if([u.path hasPrefix:@"/i/media/"])u.path=[@"/1.1/media/" stringByAppendingString:[u.path substringFromIndex:9]];
 }else{u.host=@"api.x.com";if([u.path hasPrefix:@"/i/api/"])u.path=[u.path substringFromIndex:6];}
 if(!u.URL)return source;
 if(operation)*operation=Operation(source,kind);
 NSMutableURLRequest *r=[source mutableCopy];r.URL=u.URL;
 [r setValue:NativeBearer forHTTPHeaderField:@"Authorization"];
 // iOS 9/10 NSURLSession cannot decode Brotli/Zstandard. Advertising those
 // encodings produces HTTP 200 bodies that neither the adapter nor UI can read.
 [r setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];
 for(NSString *name in @[@"Host",@"Origin",@"Referer",@"sec-fetch-site",@"sec-fetch-mode",@"sec-fetch-dest"])[r setValue:nil forHTTPHeaderField:name];
 [NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:r];
 // Preserve method, body/stream, multipart Content-Type, query, Cookie/CSRF,
 // timeout and cache policy. Return the original task; no retry or proxy task.
 return r;
}
static NSDictionary *TEParsedResponseSummary(NSData *data,NSURLResponse *response,NSError *error,id *parsed){
 NSInteger status=[response isKindOfClass:NSHTTPURLResponse.class]?[(NSHTTPURLResponse *)response statusCode]:0;
 id obj=(data.length&&data.length<=4*1024*1024)?[NSJSONSerialization JSONObjectWithData:data options:NSJSONReadingAllowFragments error:NULL]:nil;
 if(parsed)*parsed=obj;
 id errors=[obj isKindOfClass:NSDictionary.class]?obj[@"errors"]:nil;
 NSUInteger count=[errors isKindOfClass:NSArray.class]?[errors count]:0;
 NSMutableArray *codes=[NSMutableArray array];
 if(count)for(id e in errors){id code=[e isKindOfClass:NSDictionary.class]?e[@"code"]:nil;if([code isKindOfClass:NSNumber.class])[codes addObject:code];}
 NSString *outcome=error?@"transport-error":(status<200||status>=300)?@"http-error":count?@"api-errors":!data.length?@"empty-body":!obj?@"unparsed":@"json";
 if(!error&&status==200&&!count&&[obj isKindOfClass:NSDictionary.class]&&obj[@"data"]==NSNull.null)outcome=@"null-data";
 return @{@"status":@(status),@"bytes":@(data.length),@"errors":@(count),@"codes":codes.count?[codes componentsJoinedByString:@","]:@"none",@"transport":@(error.code),@"outcome":outcome};
}
static NSDictionary *ResponseSummary(NSData *data,NSURLResponse *response,NSError *error){return TEParsedResponseSummary(data,response,error,NULL);}
#import "FeatureDiagnostics.h"
#import "MediaStatsDiagnostics.h"
#import "VideoPlayCounts.h"
#import "VideoConfigCore.h"
#ifndef TE_TEST_BUILD
#import "VideoConfigCompat.h"
#endif
#import "VideoV2Metrics.h"
#import "CurrentMediaRead.h"
#import "RESTReadAudit.h"
#import "NativeUIFix.h"
#if defined(TE_HOME_CACHE_EXPERIMENT) && !defined(TE_TEST_BUILD)
#import "HomeCacheCompat.h"
#endif
#import "PollNativeDiagnostics.h"
#import "PollRegistryCompat.h"
#import "PollVisualProbe.h"
#import "LivePipelineNative.h"
#import "HeaderWaitCompat.h"
#import "StreamingRelay.h"
#import "AccountDiagnostics.h"
#import "TimelineTiming.h"
#if defined(TE_INDEPENDENT_BUILD) && !defined(TE_TEST_BUILD)
#import "standalone/LegacyProtocol.h"
#import "standalone/FeatureOverrides.h"
#endif
#ifndef TE_TEST_BUILD
static pthread_mutex_t TEHeaderValidationLock=PTHREAD_MUTEX_INITIALIZER;
static NSURLRequest *TEHeaderValidationSource;
static BOOL TEHeaderValidationStarted;
static void TEValidateNativeAccountHeader(void){
 if(!TEClientHeaderReady())return;
 pthread_mutex_lock(&TEHeaderValidationLock);NSURLRequest *source=TEHeaderValidationSource;BOOL skip=TEHeaderValidationStarted||!source;if(!skip)TEHeaderValidationStarted=YES;pthread_mutex_unlock(&TEHeaderValidationLock);if(skip)return;
 NSMutableURLRequest *read=[source mutableCopy];read.URL=[NSURL URLWithString:@"https://x.com/i/api/1.1/account/settings.json"];read.HTTPMethod=@"GET";read.HTTPBody=nil;read.HTTPBodyStream=nil;
 [read setValue:nil forHTTPHeaderField:@"Content-Type"];[read setValue:nil forHTTPHeaderField:@"Content-Length"];
 NSMutableURLRequest *signedRead=TESignedAccountAPIRequest(read);if(!signedRead)return;[signedRead setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];[NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:signedRead];
 NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),signedRead,^(NSData *data,NSURLResponse *response,NSError *error){
  NSDictionary *summary=ResponseSummary(data,response,error);Log([NSString stringWithFormat:@"native-header service-check status=%@ errors=%@ codes=%@ outcome=%@",summary[@"status"],summary[@"errors"],summary[@"codes"],summary[@"outcome"]]);
  pthread_mutex_lock(&TEHeaderValidationLock);TEHeaderValidationSource=nil;pthread_mutex_unlock(&TEHeaderValidationLock);
 });[task resume];
}
static void TECaptureHeaderValidationSource(NSURLRequest *source){
 pthread_mutex_lock(&TEHeaderValidationLock);if(!TEHeaderValidationStarted&&!TEHeaderValidationSource)TEHeaderValidationSource=[source copy];pthread_mutex_unlock(&TEHeaderValidationLock);TEValidateNativeAccountHeader();
}
#endif
static TECompletion Observed(NSString *op,NSURLRequest *request,NSURLRequest *original,TECompletion completion){
 NSTimeInterval created=NSProcessInfo.processInfo.systemUptime;
 return ^(NSData *data,NSURLResponse *response,NSError *error){
  NSTimeInterval arrived=NSProcessInfo.processInfo.systemUptime;
  NSDictionary *bookmarkOrder=nil;NSTimeInterval adapted=0;
  // The expanded response is freed here, before the app expands its own copy.
  @autoreleasepool{
  id parsed=nil;NSDictionary *s=TEParsedResponseSummary(data,response,error,&parsed);
  if([op isEqual:@"Bookmarks"])TEBookmarkDiagnostic(parsed,request);
  if([op isEqual:@"TweetDetail"]&&[s[@"status"]integerValue]==200&&parsed){NSUInteger flatUsers=0,flatTweets=0;id normalized=TEFlatDetailResults(parsed,0,&flatUsers,&flatTweets);if(normalized!=parsed){NSData *encoded=[NSJSONSerialization dataWithJSONObject:normalized options:0 error:NULL];if(encoded){parsed=normalized;data=encoded;}}Log([NSString stringWithFormat:@"detail-flat users=%lu tweets=%lu",(unsigned long)flatUsers,(unsigned long)flatTweets]);}
  if([s[@"status"]integerValue]==200&&parsed){NSUInteger found=0,patched=0;id adapted=TEInjectPollCards(parsed,0,&found,&patched);if(adapted!=parsed){NSData *encoded=[NSJSONSerialization dataWithJSONObject:adapted options:0 error:NULL];if(encoded){parsed=adapted;data=encoded;}}if(found||[op isEqual:@"TweetDetail"]||[op isEqual:@"SearchTimeline"])Log([NSString stringWithFormat:@"poll-cards op=%@ found=%lu patched=%lu",op,(unsigned long)found,(unsigned long)patched]);}
  if([op isEqual:@"TweetDetail"]){NSDictionary *vars=RequestVariables(request),*quote=TEFocalQuoteSummary(parsed,vars[@"focalTweetId"]?:vars[@"tweetId"],0),*focal=TEFocalPollSummary(parsed,vars[@"focalTweetId"]?:vars[@"tweetId"],0);Log([NSString stringWithFormat:@"quote-response present=%d is_quote=%d quote_id=%d nested=%d type=%@",[quote[@"present"]boolValue],[quote[@"is_quote"]boolValue],[quote[@"quote_id"]boolValue],[quote[@"nested"]boolValue],quote[@"type"]?:@"absent"]);Log([NSString stringWithFormat:@"poll-focal present=%d card=%d legacy=%d type=%@",[focal[@"present"]boolValue],[focal[@"card"]boolValue],[focal[@"legacy"]boolValue],focal[@"type"]?:@"absent"]);
#if !defined(TE_TEST_BUILD) && TE_DIAGNOSTIC_PROBES
   if([(vars[@"focalTweetId"]?:vars[@"tweetId"])isEqual:@"1604617643973124097"]&&[focal[@"card"]boolValue])TEProbePublicPollUI();
#endif
  }
  if(TETranslationTimelineOperation(op)&&[s[@"status"]integerValue]==200&&![s[@"errors"]integerValue]&&!error){NSUInteger budget=4096;TECacheTranslationTimeline(parsed,request,0,&budget);if([op isEqual:@"TweetDetail"])TECacheTranslationTweet(parsed,request);}
#ifndef TE_TEST_BUILD
  if([s[@"status"]integerValue]==200&&[original.HTTPMethod isEqual:@"GET"]&&[original.URL.host isEqual:@"x.com"]&&SessionCookie(original))TECaptureHeaderValidationSource(original);
#endif
  Log([NSString stringWithFormat:@"result op=%@ status=%@ bytes=%@ errors=%@ codes=%@ transport=%@ outcome=%@ endpoint=%@",op,s[@"status"],s[@"bytes"],s[@"errors"],s[@"codes"],s[@"transport"],s[@"outcome"],SafeEndpoint(request)]);
  if([op isEqual:@"PollCAPIClientWeb"])TEPollCAPISummary(request,parsed);
  if([op hasPrefix:@"LivePipeline"])Log([NSString stringWithFormat:@"pipeline session_header=%d reason=%@",[request valueForHTTPHeaderField:@"LivePipeline-Session"].length>0,TEPipelineErrorLabels(parsed)]);
  if(data.length&&data.length<4*1024*1024){
   id obj=parsed;
   if([op hasPrefix:@"SavedSearches"])Log([NSString stringWithFormat:@"saved-search-result array=%d entries=%lu",[obj isKindOfClass:NSArray.class],(unsigned long)([obj isKindOfClass:NSArray.class]?[obj count]:0)]);
   // Known 404/403 probes and full-tree schema scans are disabled on the UI path.
   pthread_mutex_lock(&TEVideoLock);BOOL hasCounts=TEVideoCounts.count>0;pthread_mutex_unlock(&TEVideoLock);
   NSUInteger countPatches=0;id adapted=hasCounts?TEEnrichVideoCounts(obj,0,&countPatches):obj;
   if(countPatches){NSData *converted=[NSJSONSerialization dataWithJSONObject:adapted options:0 error:NULL];if(converted.length){data=converted;Log([NSString stringWithFormat:@"video-count adapter patched=%lu",(unsigned long)countPatches]);}}
   if([request.URL.path hasSuffix:@"/guide.json"]){
    const unsigned char *bytes=data.bytes;BOOL gzip=data.length>2&&bytes[0]==31&&bytes[1]==139;
    NSString *mime=response.MIMEType;NSString *format=[@[@"application/json",@"application/x-protobuf",@"application/octet-stream",@"text/html",@"text/javascript"]containsObject:mime]?mime:@"other";
    NSString *encoding=[response isKindOfClass:NSHTTPURLResponse.class]?[(NSHTTPURLResponse *)response allHeaderFields][@"Content-Encoding"]:nil;
    if(!encoding&&[response isKindOfClass:NSHTTPURLResponse.class])for(NSString *key in [(NSHTTPURLResponse *)response allHeaderFields])if([key.lowercaseString isEqual:@"content-encoding"])encoding=[(NSHTTPURLResponse *)response allHeaderFields][key];
    if(![@[@"gzip",@"deflate",@"br",@"zstd",@"identity"]containsObject:encoding])encoding=encoding?@"other":@"absent";
    BOOL zstd=data.length>=4&&bytes[0]==0x28&&bytes[1]==0xb5&&bytes[2]==0x2f&&bytes[3]==0xfd;
    Log([NSString stringWithFormat:@"guide-schema mime=%@ encoding=%@ gzip=%d zstd=%d parsed=%d trends=%lu keys=%@",format,encoding,gzip,zstd,obj!=nil,(unsigned long)TrendCount(obj,0),[SchemaKeys(obj)componentsJoinedByString:@","]]);
    if(obj){static NSUInteger shapes=0;pthread_mutex_lock(&LogLock);BOOL emit=shapes++<2;pthread_mutex_unlock(&LogLock);
     if(emit){NSData *shape=[NSJSONSerialization dataWithJSONObject:SchemaShape(obj,0) options:0 error:NULL];if(shape.length<24000)Log([@"guide-shape " stringByAppendingString:[[NSString alloc]initWithData:shape encoding:NSUTF8StringEncoding]]);}
    }
   }
  }
  if([op isEqual:@"SearchTimeline"]&&data.length&&data.length<4*1024*1024){
   id obj=parsed;NSUInteger tweets=0,users=0,photos=0,videos=0;
   CountSearchObjects(obj,&tweets,&users,&photos,&videos,0);
   Log([NSString stringWithFormat:@"search-result product=%@ tweets=%lu users=%lu photos=%lu videos=%lu",SafeMode(RequestVariables(request)[@"product"]),(unsigned long)tweets,(unsigned long)users,(unsigned long)photos,(unsigned long)videos]);
  }
  if([op hasPrefix:@"LegacyList"]&&!error&&[(NSHTTPURLResponse *)response statusCode]==200&&data.length){
   id converted=TEListResponse(parsed,original);
   if(converted){NSData *encoded=[NSJSONSerialization dataWithJSONObject:converted options:0 error:NULL];if(encoded)data=encoded;Log([NSString stringWithFormat:@"list-compat kind=%@ entries=%lu",op,(unsigned long)([converted isKindOfClass:NSArray.class]?[converted count]:[converted[@"users"]count])]);}
   else error=[NSError errorWithDomain:@"TEListCompatibility" code:1 userInfo:@{NSLocalizedDescriptionKey:@"The list response could not be converted."}];
  }
  if([op isEqual:@"TranslationStratoWeb"]&&[s[@"status"]integerValue]==200&&!error){NSDictionary *legacy=TELegacyTranslation(parsed,request,original);if(legacy){data=[NSJSONSerialization dataWithJSONObject:legacy options:0 error:NULL];Log(@"translation response_text=1 legacy_model=1");}else{Log(@"translation legacy_model=0");error=[NSError errorWithDomain:@"TETranslationCompatibility" code:1 userInfo:@{NSLocalizedDescriptionKey:@"翻訳結果を表示できません。投稿を開き直してからもう一度お試しください。"}];}}
  adapted=NSProcessInfo.processInfo.systemUptime;
  bookmarkOrder=([op isEqual:@"Bookmarks"]&&[s[@"status"]integerValue]==200&&![s[@"errors"]integerValue]&&!error)?TEBookmarkOrderContext(parsed):nil;
  if(bookmarkOrder){NSMutableDictionary *context=[bookmarkOrder mutableCopy];id cursor=RequestVariables(request)[@"cursor"];context[@"fresh"]=@(![cursor isKindOfClass:NSString.class]||![cursor length]);bookmarkOrder=context;}
  if([op isEqual:@"Bookmarks"])Log([NSString stringWithFormat:@"bookmark-order context_ready=%d",bookmarkOrder!=nil]);
  }
  TEBookmarkWithOrderContext(bookmarkOrder,^{if(completion)completion(data,response,error);});
  Log([NSString stringWithFormat:@"timing op=%@ wait_ms=%.0f adapter_ms=%.0f caller_ms=%.0f",op,(arrived-created)*1000,(adapted-arrived)*1000,(NSProcessInfo.processInfo.systemUptime-adapted)*1000]);
 };
}
static NSURLRequest *PrepareBody(NSURLRequest *r,NSString **op,NSString *api,NSData *bodyHint){
#ifdef TE_INDEPENDENT_BUILD
 NSData *sourceBody=bodyHint?:r.HTTPBody;if(sourceBody){NSMutableURLRequest *copy=[r mutableCopy];if(!copy.HTTPBody&&!copy.HTTPBodyStream)copy.HTTPBody=sourceBody;[NSURLProtocol setProperty:sourceBody forKey:TEStandaloneOriginalBodyKey inRequest:copy];r=copy;}
#endif
 ProfileRequestDiagnostic(r);
 LegacySearchDiagnostic(r);
 r=TEMarkLegacyPoll(r,bodyHint);
 r=NormalizeLegacyGuide(NormalizeLegacySearch(r));
 TECaptureCardSession(r);
 if([api isEqual:@"data-completion"]&&TEListKind(r)){NSMutableURLRequest *marked=[r mutableCopy];[NSURLProtocol setProperty:@YES forKey:TEListAdapterKey inRequest:marked];r=marked;}
 NSURLRequest *out=NativeRequest(r,op);
 if([out.URL.path hasSuffix:@"/guide.json"]){
  NSMutableDictionary *modes=[NSMutableDictionary dictionary];for(NSURLQueryItem *item in [NSURLComponents componentsWithURL:out.URL resolvingAgainstBaseURL:NO].queryItems)if([@[@"initial_tab_id",@"candidate_source",@"tab_category"]containsObject:item.name]){
   modes[item.name]=[@[@"trending",@"trends",@"for-you",@"news_unified",@"sports_unified",@"entertainment_unified",@"fun",@"trends_tab",@"events_tab",@"sc_category"]containsObject:item.value]?item.value:@"other";
  }
  Log([NSString stringWithFormat:@"guide-request initial=%@ source=%@ legacy=%@",modes[@"initial_tab_id"]?:@"absent",modes[@"candidate_source"]?:@"absent",modes[@"tab_category"]?:@"absent"]);
 }
 if(*op)Log([NSString stringWithFormat:@"attempt op=%@ route=%@ method=%@ task=%@ endpoint=%@",*op,[*op hasSuffix:@"ClientWeb"]?@"web-api":[*op hasSuffix:@"Web"]?@"original":@"native",out.HTTPMethod?:@"GET",api,SafeEndpoint(out)]);
 if([*op isEqual:@"SearchTimeline"])Log([NSString stringWithFormat:@"search-request product=%@",SafeMode(RequestVariables(out)[@"product"])]);
 return out;
}
static NSURLRequest *Prepare(NSURLRequest *r,NSString **op,NSString *api){return PrepareBody(r,op,api,nil);}
static NSURLSessionDataTask *DataCompletion(NSURLSession *s,SEL sel,NSURLRequest *r,TECompletion done){BOOL pollWrite=[r.HTTPMethod isEqual:@"POST"]&&[@[@"caps.x.com",@"caps.twitter.com"]containsObject:r.URL.host.lowercaseString]&&[r.URL.path isEqual:@"/v2/capi/passthrough/1"];NSTimeInterval start=pollWrite?NSProcessInfo.processInfo.systemUptime:0;if(pollWrite)Log(@"poll-ui-update event=transport-enter");NSString *op=nil;NSURLRequest *out=Prepare(r,&op,@"data-completion");if(pollWrite)Log([NSString stringWithFormat:@"poll-ui-update event=transport-prepared elapsed_ms=%.0f",(NSProcessInfo.processInfo.systemUptime-start)*1000]);NSURLSessionDataTask *stream=TEPipelineRelayTask(s,out);if(stream)return stream;return OrigDataCompletion(s,sel,out,op?Observed(op,out,r,done):done);}
static NSURLSessionDataTask *Data(NSURLSession *s,SEL sel,NSURLRequest *r){NSString *op=nil;return OrigData(s,sel,Prepare(r,&op,@"data-delegate"));}
static NSURLSessionUploadTask *UploadDataCompletion(NSURLSession *s,SEL sel,NSURLRequest *r,NSData *body,TECompletion done){NSString *op=nil;NSURLRequest *out=PrepareBody(r,&op,@"upload-data-completion",body);return OrigUploadDataCompletion(s,sel,out,body,op?Observed(op,out,r,done):done);}
static NSURLSessionUploadTask *UploadFileCompletion(NSURLSession *s,SEL sel,NSURLRequest *r,NSURL *file,TECompletion done){NSString *op=nil;
#ifdef TE_INDEPENDENT_BUILD
 r=TEStandaloneMarkFile(r,file);
#endif
 NSURLRequest *out=Prepare(r,&op,@"upload-file-completion");return OrigUploadFileCompletion(s,sel,out,file,op?Observed(op,out,r,done):done);}
static NSURLSessionUploadTask *UploadData(NSURLSession *s,SEL sel,NSURLRequest *r,NSData *body){NSString *op=nil;return OrigUploadData(s,sel,PrepareBody(r,&op,@"upload-data-delegate",body),body);}
static NSURLSessionUploadTask *UploadFile(NSURLSession *s,SEL sel,NSURLRequest *r,NSURL *file){NSString *op=nil;
#if TE_INDEPENDENT_BUILD
 r=TEStandaloneMarkFile(r,file);
#endif
 return OrigUploadFile(s,sel,Prepare(r,&op,@"upload-file-delegate"),file);}
#ifndef TE_TEST_BUILD
#import "AutoplayCompat.h"
#import "TextMeasureCompat.h"
#ifdef TE_SCROLL_FRAME_PROBE
#import "ScrollFrameProbe.h"
#endif
static void TEInstallSessionHooks(void){
 MSHookMessageEx(NSURLSession.class,@selector(dataTaskWithRequest:completionHandler:),(IMP)DataCompletion,(IMP *)&OrigDataCompletion);
 MSHookMessageEx(NSURLSession.class,@selector(dataTaskWithRequest:),(IMP)Data,(IMP *)&OrigData);
 MSHookMessageEx(NSURLSession.class,@selector(uploadTaskWithRequest:fromData:completionHandler:),(IMP)UploadDataCompletion,(IMP *)&OrigUploadDataCompletion);
 MSHookMessageEx(NSURLSession.class,@selector(uploadTaskWithRequest:fromFile:completionHandler:),(IMP)UploadFileCompletion,(IMP *)&OrigUploadFileCompletion);
 MSHookMessageEx(NSURLSession.class,@selector(uploadTaskWithRequest:fromData:),(IMP)UploadData,(IMP *)&OrigUploadData);
 MSHookMessageEx(NSURLSession.class,@selector(uploadTaskWithRequest:fromFile:),(IMP)UploadFile,(IMP *)&OrigUploadFile);
}
#import "ShareExtension.h"
__attribute__((constructor)) static void Install(void){@autoreleasepool{
 // Twitter 5.x is handled by TweetEnablerPlusLegacy.dylib (same bundle ID).
 NSString *appVersion=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
 if([appVersion isKindOfClass:NSString.class]&&[appVersion integerValue]<7)return;
#ifdef TE_INDEPENDENT_BUILD
 TEStandaloneInstallProtocol();TEStandaloneInstallFeatures();
#endif
 if([NSBundle.mainBundle.bundleIdentifier isEqual:@"com.atebits.Tweetie2.ShareExtension"]){
  // Only posting happens here; the timeline and video fixes stay in the app.
  LogPath=[NSHomeDirectory() stringByAppendingPathComponent:@"Documents/TETransportFix.log"];
  TEInstallShareExtension();TEEnsureHeaderBootstrap();Log(@"loaded " TE_BUILD_VERSION " share extension");return;
 }
 dispatch_async(dispatch_get_main_queue(),^{
 LogPath=[NSHomeDirectory() stringByAppendingPathComponent:@"Documents/TETransportFix.log"];
 InstallNativeUIFixes();
#ifdef TE_HOME_CACHE_EXPERIMENT
 TEInstallHomeCacheCompat();
#endif
 TEInstallVideoCountHook();
 TEInstallVideoConfigCompat();TEInstallAutoplayCompat();TEInstallTextMeasureCompat();
#if TE_DIAGNOSTIC_PROBES
 TEInstallPollNativeDiagnostics();
 TEInstallQuoteDiagnostics();
 TEInstallBookmarkBuilderProbe();
#endif
 TEInstallBookmarkOrderHook();
 TEInstallPollRegistryCompat();
 TEInstallNativePipelineDiagnostics();
 TEInstallPollPostBridge();
 TEInstallStreamingRelay();
 TEInstallSessionHooks();
 [[NSNotificationCenter defaultCenter]addObserverForName:TEHeaderReadyNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *notification){TEValidateNativeAccountHeader();}];
 TEEnsureHeaderBootstrap();
 Log(@"loaded " TE_BUILD_VERSION " source reconstruction");
#ifdef TE_INDEPENDENT_BUILD
 Log(@"standalone source protocol active");
 dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{TEWebSessionShareAll();});
#endif
#ifdef TE_SCROLL_FRAME_PROBE
 TEInstallScrollProbeControl();
#endif
});}}
#endif
