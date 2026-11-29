// Runs only on the public-video worker or the explicit live diagnostic.
static id TEVideoPublicJSON(NSURLRequest *request,NSInteger *status){
 if(!request)return nil;static NSURLSession *session;static dispatch_once_t once;dispatch_once(&once,^{NSURLSessionConfiguration *cfg=[NSURLSessionConfiguration ephemeralSessionConfiguration];cfg.HTTPCookieStorage=nil;cfg.HTTPShouldSetCookies=NO;cfg.URLCache=nil;cfg.HTTPAdditionalHeaders=@{};session=[NSURLSession sessionWithConfiguration:cfg];});
 dispatch_semaphore_t ready=dispatch_semaphore_create(0);NSMutableDictionary *received=[NSMutableDictionary dictionary];
 NSURLSessionDataTask *task=OrigDataCompletion(session,@selector(dataTaskWithRequest:completionHandler:),request,^(NSData *data,NSURLResponse *response,NSError *error){NSInteger code=[response isKindOfClass:NSHTTPURLResponse.class]?[(NSHTTPURLResponse *)response statusCode]:0;received[@"status"]=@(code);if(!error&&code==200&&data.length&&data.length<512*1024){id value=[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL];if(value)received[@"value"]=value;}dispatch_semaphore_signal(ready);});[task resume];
 if(dispatch_semaphore_wait(ready,dispatch_time(DISPATCH_TIME_NOW,18*NSEC_PER_SEC))){[task cancel];if(status)*status=0;return nil;}if(status)*status=[received[@"status"]integerValue];return received[@"value"];
}
