#include <errno.h>
#include <limits.h>
#include <float.h>
#import <objc/message.h>
static pthread_mutex_t TEVideoLock=PTHREAD_MUTEX_INITIALIZER;
static NSMutableDictionary *TEVideoCounts,*TEVideoPending,*TEVideoFailures;
static NSMutableArray *TEVideoQueue;
static NSUInteger TEVideoActive;
static NSTimeInterval TEVideoPauseUntil;
static NSNumber *TEUnsignedCount(id value){
 if([value isKindOfClass:NSNumber.class]){
  if(CFGetTypeID((__bridge CFTypeRef)value)==CFBooleanGetTypeID())return nil;
  value=[value stringValue];
 }
 if(![value isKindOfClass:NSString.class]||![value length]||[value length]>20||[value rangeOfCharacterFromSet:[[NSCharacterSet characterSetWithCharactersInString:@"0123456789"]invertedSet]].location!=NSNotFound)return nil;
 errno=0;char *end=NULL;unsigned long long count=strtoull([value UTF8String],&end,10);
 if(errno==ERANGE||!end||*end)return nil;return @(count);
}
static NSString *TEVideoPosterKey(id value){
 if([value isKindOfClass:NSDictionary.class])value=value[@"url"];
 if(![value isKindOfClass:NSString.class])return nil;
 NSURLComponents *url=[NSURLComponents componentsWithString:value];
 if(![@[@"https",@"http"]containsObject:url.scheme.lowercaseString]||![url.host.lowercaseString isEqual:@"pbs.twimg.com"]||url.user.length||url.password.length||!url.path.length)return nil;
 return [@"pbs.twimg.com" stringByAppendingString:url.percentEncodedPath];
}
static NSNumber *TEPublicVideoCount(id obj,NSString *tweetID,NSString *poster){
 if(![obj isKindOfClass:NSDictionary.class]||![obj[@"id_str"]isEqual:tweetID]||![obj[@"video"]isKindOfClass:NSDictionary.class])return nil;
 NSDictionary *video=obj[@"video"];NSString *key=TEVideoPosterKey(video[@"poster"]);
 if(!key||![key isEqual:poster])return nil;
 return TEUnsignedCount(video[@"viewCount"]);
}
static NSNumber *TECachedVideoCount(id poster){
 NSString *key=TEVideoPosterKey(poster);if(!key)return nil;
 pthread_mutex_lock(&TEVideoLock);NSDictionary *entry=TEVideoCounts[key];
 NSNumber *count=(entry&&NSDate.date.timeIntervalSince1970-[entry[@"at"]doubleValue]<900)?entry[@"count"]:nil;
 pthread_mutex_unlock(&TEVideoLock);return count;
}
static void TEStoreVideoCount(NSString *key,NSNumber *count){
 if(!key||!count||!count.unsignedLongLongValue)return;pthread_mutex_lock(&TEVideoLock);
 if(!TEVideoCounts)TEVideoCounts=[NSMutableDictionary dictionary];
 if(TEVideoCounts.count>=128&&!TEVideoCounts[key]){
  NSString *oldest=nil;double stamp=DBL_MAX;
  for(NSString *candidate in TEVideoCounts){double at=[TEVideoCounts[candidate][@"at"]doubleValue];if(at<stamp){stamp=at;oldest=candidate;}}
  if(oldest)[TEVideoCounts removeObjectForKey:oldest];
 }
 TEVideoCounts[key]=@{@"count":count,@"at":@(NSDate.date.timeIntervalSince1970)};
 pthread_mutex_unlock(&TEVideoLock);
}
static id TEEnrichVideoCounts(id value,NSUInteger depth,NSUInteger *patched){
 if(depth>35)return value;
 if([value isKindOfClass:NSDictionary.class]){
  NSMutableDictionary *copy=nil;
  for(id key in value){id child=TEEnrichVideoCounts(value[key],depth+1,patched);if(child!=value[key]){if(!copy)copy=[value mutableCopy];copy[key]=child;}}
  NSDictionary *current=copy?:value;
  if([current[@"type"]isEqual:@"video"]){
   NSNumber *count=TECachedVideoCount(current[@"media_url_https"]);
   NSDictionary *oldExt=[current[@"ext"]isKindOfClass:NSDictionary.class]?current[@"ext"]:nil;
   NSDictionary *oldStats=[oldExt[@"mediaStats"]isKindOfClass:NSDictionary.class]?oldExt[@"mediaStats"]:nil;
   NSDictionary *r=[oldStats[@"r"]isKindOfClass:NSDictionary.class]?oldStats[@"r"]:nil;
   NSDictionary *ok=[r[@"ok"]isKindOfClass:NSDictionary.class]?r[@"ok"]:nil;
   if(count&&!TEUnsignedCount(ok[@"viewCount"])){
    if(!copy)copy=[value mutableCopy];NSMutableDictionary *ext=oldExt?[oldExt mutableCopy]:[NSMutableDictionary dictionary];
    ext[@"mediaStats"]=@{@"r":@{@"ok":@{@"viewCount":count}}};copy[@"ext"]=ext;(*patched)++;
   }
  }return copy?:value;
 }
 if([value isKindOfClass:NSArray.class]){
  NSMutableArray *copy=nil;NSUInteger i=0;for(id item in value){id child=TEEnrichVideoCounts(item,depth+1,patched);if(child!=item){if(!copy)copy=[value mutableCopy];copy[i]=child;}i++;}return copy?:value;
 }return value;
}
static void TEAbsorbNativeVideoStats(id value,NSUInteger depth){
 if(depth>35)return;
 if([value isKindOfClass:NSDictionary.class]){
  if([value[@"type"]isEqual:@"video"]){
   NSDictionary *ext=[value[@"ext"]isKindOfClass:NSDictionary.class]?value[@"ext"]:nil;
   NSDictionary *stats=[ext[@"mediaStats"]isKindOfClass:NSDictionary.class]?ext[@"mediaStats"]:nil;
   NSDictionary *r=[stats[@"r"]isKindOfClass:NSDictionary.class]?stats[@"r"]:nil;
   NSDictionary *ok=[r[@"ok"]isKindOfClass:NSDictionary.class]?r[@"ok"]:nil;
   NSNumber *count=TEUnsignedCount(ok[@"viewCount"]);if(count)TEStoreVideoCount(TEVideoPosterKey(value[@"media_url_https"]),count);
  }
  for(id key in value)TEAbsorbNativeVideoStats(value[key],depth+1);
 }else if([value isKindOfClass:NSArray.class])for(id child in value)TEAbsorbNativeVideoStats(child,depth+1);
}
static unsigned long long (*TEOriginalVideoCount)(id,SEL);
static unsigned long long TENativeVideoCount(id media,SEL command){
 unsigned long long original=TEOriginalVideoCount(media,command);if(original)return original;
 pthread_mutex_lock(&TEVideoLock);BOOL available=TEVideoCounts.count>0;pthread_mutex_unlock(&TEVideoLock);if(!available)return original;
 id poster=((id(*)(id,SEL))objc_msgSend)(media,sel_registerName("mediaURL"));
 NSNumber *count=TECachedVideoCount(poster);return count?count.unsignedLongLongValue:original;
}
#ifndef TE_TEST_BUILD
static void TEPumpVideoQueue(void);
static void TEQueueVideoCount(NSString *tweet,NSString *poster){
 if(!TEMediaNumericID(tweet)||!poster)return;
 pthread_mutex_lock(&TEVideoLock);
 if(!TEVideoPending)TEVideoPending=[NSMutableDictionary dictionary];if(!TEVideoFailures)TEVideoFailures=[NSMutableDictionary dictionary];if(!TEVideoQueue)TEVideoQueue=[NSMutableArray array];
 BOOL duplicate=TEVideoPending[poster]!=nil||(TEVideoCounts[poster]&&NSDate.date.timeIntervalSince1970-[TEVideoCounts[poster][@"at"]doubleValue]<900)||NSDate.date.timeIntervalSince1970-[TEVideoFailures[poster]doubleValue]<120;
 if(!duplicate&&TEVideoQueue.count<24){TEVideoPending[poster]=@YES;[TEVideoQueue addObject:@{@"tweet":tweet,@"poster":poster}];}
 pthread_mutex_unlock(&TEVideoLock);if(!duplicate)TEPumpVideoQueue();
}
static void TEPumpVideoQueue(void){
 pthread_mutex_lock(&TEVideoLock);if(TEVideoActive>=2||!TEVideoQueue.count||NSDate.date.timeIntervalSince1970<TEVideoPauseUntil){pthread_mutex_unlock(&TEVideoLock);return;}
 NSDictionary *entry=TEVideoQueue.firstObject;[TEVideoQueue removeObjectAtIndex:0];TEVideoActive++;pthread_mutex_unlock(&TEVideoLock);
 NSMutableURLRequest *request=TEPublicMediaReadRequest(entry[@"tweet"]);
 NSURLSessionConfiguration *config=[NSURLSessionConfiguration ephemeralSessionConfiguration];config.HTTPCookieStorage=nil;config.HTTPShouldSetCookies=NO;config.HTTPAdditionalHeaders=@{};
 NSURLSession *session=[NSURLSession sessionWithConfiguration:config];
 NSURLSessionDataTask *task=OrigDataCompletion(session,@selector(dataTaskWithRequest:completionHandler:),request,^(NSData *data,NSURLResponse *response,NSError *error){
  NSDictionary *summary=ResponseSummary(data,response,error);id obj=(data.length&&data.length<2*1024*1024)?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;
  NSNumber *count=[summary[@"status"]integerValue]==200?TEPublicVideoCount(obj,entry[@"tweet"],entry[@"poster"]):nil;
  if(count)TEStoreVideoCount(entry[@"poster"],count);
  pthread_mutex_lock(&TEVideoLock);[TEVideoPending removeObjectForKey:entry[@"poster"]];
  if(!count){if(TEVideoFailures.count>=128&&!TEVideoFailures[entry[@"poster"]]){NSString *oldest=nil;double at=DBL_MAX;for(NSString *key in TEVideoFailures)if([TEVideoFailures[key]doubleValue]<at){at=[TEVideoFailures[key]doubleValue];oldest=key;}if(oldest)[TEVideoFailures removeObjectForKey:oldest];}TEVideoFailures[entry[@"poster"]]=@(NSDate.date.timeIntervalSince1970);}
  BOOL throttled=[summary[@"status"]integerValue]==429;if(throttled)TEVideoPauseUntil=NSDate.date.timeIntervalSince1970+120;TEVideoActive--;pthread_mutex_unlock(&TEVideoLock);
  Log([NSString stringWithFormat:@"video-count source=official-embed status=%@ valid=%d nonzero=%d",summary[@"status"],count!=nil,count.unsignedLongLongValue>0]);
  if(!count&&[obj isKindOfClass:NSDictionary.class]){id video=[obj[@"video"]isKindOfClass:NSDictionary.class]?obj[@"video"]:nil;id value=video[@"viewCount"];NSString *type=[value isKindOfClass:NSNumber.class]?@"number":[value isKindOfClass:NSString.class]?@"string":value==NSNull.null?@"null":@"absent";
   Log([NSString stringWithFormat:@"video-count unavailable type=%@ tweet-match=%d poster-match=%d",type,[obj[@"id_str"]isEqual:entry[@"tweet"]],[TEVideoPosterKey(video[@"poster"])isEqual:entry[@"poster"]]]);
  }
  [session finishTasksAndInvalidate];dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)((throttled?120.0:0.5)*NSEC_PER_SEC)),dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT,0),^{TEPumpVideoQueue();});
 });[task resume];TEPumpVideoQueue();
}
static void TEConsiderVideoCounts(id value,NSUInteger depth){
 if(depth>35)return;
 if([value isKindOfClass:NSDictionary.class]){
  NSDictionary *legacy=[value[@"legacy"]isKindOfClass:NSDictionary.class]?value[@"legacy"]:value;
  id entities=[legacy[@"extended_entities"]isKindOfClass:NSDictionary.class]?legacy[@"extended_entities"]:nil;
  id media=[entities[@"media"]isKindOfClass:NSArray.class]?entities[@"media"]:nil;
  NSString *tweet=TEMediaNumericID(legacy[@"id_str"])?legacy[@"id_str"]:value[@"rest_id"];
  for(id item in media)if([item isKindOfClass:NSDictionary.class]&&[item[@"type"]isEqual:@"video"]){
   NSString *source=TEMediaNumericID(item[@"source_status_id_str"])?item[@"source_status_id_str"]:tweet;
   TEQueueVideoCount(source,TEVideoPosterKey(item[@"media_url_https"]));
  }
  for(id key in value)TEConsiderVideoCounts(value[key],depth+1);
 }else if([value isKindOfClass:NSArray.class])for(id child in value)TEConsiderVideoCounts(child,depth+1);
}
static void TEInstallVideoCountHook(void){
 Class media=objc_lookUpClass("TFSTwitterEntityMedia");SEL selector=sel_registerName("videoViewCount");Method method=media?class_getInstanceMethod(media,selector):NULL;
 if(!method||method_getNumberOfArguments(method)!=2)return;char type[8]={0};method_getReturnType(method,type,sizeof(type));
 if(type[0]=='Q'&&class_getInstanceMethod(media,sel_registerName("mediaURL"))){MSHookMessageEx(media,selector,(IMP)TENativeVideoCount,(IMP *)&TEOriginalVideoCount);Log(@"native-ui video play-count model hook installed");}
}
#endif
