static NSMutableURLRequest *TERESTAuditRequest(NSURLRequest *source,NSString *path){
 if(![TEAuditReadPaths()containsObject:path]||![source.HTTPMethod isEqual:@"GET"]||![source.URL.scheme.lowercaseString isEqual:@"https"]||![source.URL.host isEqual:@"x.com"]||!SessionCookie(source))return nil;
 NSURLComponents *url=[NSURLComponents componentsWithString:[@"https://x.com/i/api" stringByAppendingString:path]];url.queryItems=@[[NSURLQueryItem queryItemWithName:@"count" value:@"20"],[NSURLQueryItem queryItemWithName:@"stringify_ids" value:@"true"]];
 NSMutableURLRequest *read=[source mutableCopy];read.URL=url.URL;read.HTTPBody=nil;read.HTTPBodyStream=nil;read.timeoutInterval=15;
 [read setValue:nil forHTTPHeaderField:@"Content-Type"];[read setValue:nil forHTTPHeaderField:@"Content-Length"];
 NSMutableURLRequest *signedRead=TESignedAccountAPIRequest(read);if(!signedRead)return nil;
 [signedRead setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];[NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:signedRead];return signedRead;
}
#ifndef TE_TEST_BUILD
static void TERESTAuditNext(NSURLRequest *source,NSUInteger index){
 if(index>=TEAuditReadPaths().count)return;NSString *path=TEAuditReadPaths()[index];NSURLRequest *probe=TERESTAuditRequest(source,path);if(!probe)return;
 NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),probe,^(NSData *data,NSURLResponse *response,NSError *error){
  NSDictionary *summary=ResponseSummary(data,response,error);id obj=(data.length&&data.length<4*1024*1024)?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;
  BOOL valid=[summary[@"status"]integerValue]==200&&![summary[@"errors"]unsignedIntegerValue]&&TEValidLegacyReadShape(path,obj);
  if(valid)TEVerifyRESTRead(path);
  Log([NSString stringWithFormat:@"api-read-audit endpoint=%@ status=%@ errors=%@ codes=%@ shape-valid=%d",path,summary[@"status"],summary[@"errors"],summary[@"codes"],valid]);
  if([summary[@"status"]integerValue]==429){Log(@"api-read-audit stopped after rate limit; no retry");return;}
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(0.5*NSEC_PER_SEC)),dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT,0),^{TERESTAuditNext(source,index+1);});
 });[task resume];
}
static void TEStartRESTReadAudit(NSURLRequest *source){
 static BOOL started=NO;pthread_mutex_lock(&TERESTPolicyLock);BOOL skip=started;started=YES;pthread_mutex_unlock(&TERESTPolicyLock);if(!skip)TERESTAuditNext(source,0);
}
#endif
