// Diagnostic comparison: original web read versus the observed native read.
// Runs after UI completion; never changes UI data, credentials, or write requests.
static NSURLRequest *TEOriginalTimelineRead(NSURLRequest *source){
 if(![source.HTTPMethod isEqual:@"GET"]||![source.URL.scheme isEqual:@"https"]||![source.URL.host isEqual:@"x.com"]||![source.URL.path hasPrefix:@"/i/api/graphql/"]||![source.URL.path.lastPathComponent isEqual:@"HomeTimeline"]||!SessionCookie(source))return nil;
 NSMutableURLRequest *r=[source mutableCopy];[r setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];[NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:r];return r;
}
#ifndef TE_TEST_BUILD
static void TECompareTimelineTiming(NSURLRequest *source,NSUInteger nativeBytes,double nativeWait){
 NSURLRequest *r=TEOriginalTimelineRead(source);if(!r)return;
 static NSUInteger remaining=3;pthread_mutex_lock(&LogLock);BOOL run=remaining>0;if(run)remaining--;pthread_mutex_unlock(&LogLock);if(!run)return;
 dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_LOW,0),^{
  NSTimeInterval start=NSProcessInfo.processInfo.systemUptime;
  NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),r,^(NSData *data,NSURLResponse *response,NSError *error){
   double elapsed=(NSProcessInfo.processInfo.systemUptime-start)*1000;id obj=nil;NSDictionary *summary=TEParsedResponseSummary(data,response,error,&obj);NSUInteger tweets=0,users=0,photos=0,videos=0;CountSearchObjects(obj,&tweets,&users,&photos,&videos,0);
   Log([NSString stringWithFormat:@"timeline-compare web_status=%@ web_errors=%@ web_ms=%.0f native_wait_ms=%.0f web_bytes=%lu native_bytes=%lu tweet_objects=%lu",summary[@"status"],summary[@"errors"],elapsed,nativeWait,(unsigned long)data.length,(unsigned long)nativeBytes,(unsigned long)tweets]);
  });[task resume];
 });
}
#endif
