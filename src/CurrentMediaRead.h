// One current TweetDetail read, independent of the UI completion's critical path.
static NSURLRequest *TECurrentMediaRequest(NSURLRequest *source,NSString *ident){
 if(!TEMediaNumericID(ident)||![source.HTTPMethod isEqual:@"GET"]||!SessionCookie(source)||![source.URL.scheme isEqual:@"https"]||![@[@"x.com",@"api.x.com"]containsObject:source.URL.host])return nil;
 NSDictionary *vars=@{@"focalTweetId":ident,@"with_rux_injections":@YES,@"includePromotedContent":@YES,@"withCommunity":@YES,@"withQuickPromoteEligibilityTweetFields":@YES,@"withBirdwatchNotes":@YES,@"withVoice":@YES,@"withV2Timeline":@YES};
 NSURLComponents *u=[NSURLComponents componentsWithString:@"https://api.x.com/graphql/dQDdKtt882nl-Km98FJGSQ/TweetDetail"];NSMutableArray *items=[NSMutableArray array];
 for(NSString *key in @[@"variables",@"features",@"fieldToggles"]){id obj=[key isEqual:@"variables"]?vars:[key isEqual:@"features"]?TEListDefaultFeatures():@{@"withArticleRichContentState":@YES,@"withArticlePlainText":@NO,@"withArticleSummaryText":@YES,@"withArticleVoiceOver":@YES,@"withGrokAnalyze":@NO,@"withDisallowedReplyControls":@NO};NSData *data=[NSJSONSerialization dataWithJSONObject:obj options:0 error:NULL];[items addObject:[NSURLQueryItem queryItemWithName:key value:[[NSString alloc]initWithData:data encoding:NSUTF8StringEncoding]]];}u.queryItems=items;
 NSMutableURLRequest *r=[source mutableCopy];r.URL=u.URL;r.HTTPBody=nil;r.HTTPBodyStream=nil;r.timeoutInterval=15;[r setValue:nil forHTTPHeaderField:@"Content-Length"];[r setValue:nil forHTTPHeaderField:@"Content-Type"];[r setValue:NativeBearer forHTTPHeaderField:@"Authorization"];[r setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];[NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:r];return r;
}
static NSUInteger TECurrentMediaCounts(id obj,NSUInteger depth){
 if(depth>35)return 0;NSUInteger found=0;
 if([obj isKindOfClass:NSDictionary.class]){
  if([obj[@"type"]isEqual:@"video"]){id stats=[obj[@"mediaStats"]isKindOfClass:NSDictionary.class]?obj[@"mediaStats"]:nil;NSNumber *count=TEUnsignedCount(stats[@"viewCount"]);NSString *poster=TEVideoPosterKey(obj[@"media_url_https"]);if(count.unsignedLongLongValue&&poster){TEStoreVideoCount(poster,count);found++;}}
  for(id key in obj)found+=TECurrentMediaCounts(obj[key],depth+1);
 }else if([obj isKindOfClass:NSArray.class])for(id item in obj)found+=TECurrentMediaCounts(item,depth+1);
 return found;
}
#ifndef TE_TEST_BUILD
static void TEInvestigateCurrentMedia(NSURLRequest *source,id obj){
 static BOOL scheduled=NO;pthread_mutex_lock(&TEVideoLock);BOOL skip=scheduled;scheduled=YES;pthread_mutex_unlock(&TEVideoLock);if(skip)return;
 dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_LOW,0),^{
  NSString *ident=TEFirstVideoTweet(obj,0);NSURLRequest *r=TECurrentMediaRequest(source,ident);if(!r){pthread_mutex_lock(&TEVideoLock);scheduled=NO;pthread_mutex_unlock(&TEVideoLock);return;}
  NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),r,^(NSData *data,NSURLResponse *response,NSError *error){
   id parsed=nil;NSDictionary *summary=TEParsedResponseSummary(data,response,error,&parsed);NSUInteger found=[summary[@"status"]integerValue]==200&&![summary[@"errors"]integerValue]?TECurrentMediaCounts(parsed,0):0;
   Log([NSString stringWithFormat:@"current-media status=%@ errors=%@ media_metrics=%lu",summary[@"status"],summary[@"errors"],(unsigned long)found]);
  });[task resume];
 });
}
#endif
