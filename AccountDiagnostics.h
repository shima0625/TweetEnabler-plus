// Bounded GET-only comparisons. Existing request session stays in process.
// No profile writes, automatic write retry, Keychain reads or credential logs.
static NSURLRequest *AccountReadProbe(NSURLRequest *source,NSString *url){
 if(![url isEqual:@"https://api.x.com/1.1/account/settings.json"]&&![url isEqual:@"https://api.twitter.com/1.1/account/settings.json"]&&![url isEqual:@"https://x.com/settings/profile"])return nil;
 NSMutableURLRequest *r=[source mutableCopy];r.URL=[NSURL URLWithString:url];r.HTTPMethod=@"GET";r.HTTPBody=nil;r.HTTPBodyStream=nil;
 for(NSString *name in @[@"Host",@"Content-Type",@"Content-Length"])[r setValue:nil forHTTPHeaderField:name];
 [r setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];
 [r setValue:[r.URL.path isEqual:@"/settings/profile"]?@"text/html":@"application/json" forHTTPHeaderField:@"Accept"];
 [NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:r];return r;
}
static void AccountCompatibilityReads(NSURLRequest *source){
 static BOOL started=NO;pthread_mutex_lock(&LogLock);BOOL skip=started;started=YES;pthread_mutex_unlock(&LogLock);if(skip)return;
 NSArray *cases=@[@[@"web-bearer-api-x",@"https://api.x.com/1.1/account/settings.json"],@[@"web-bearer-api-twitter",@"https://api.twitter.com/1.1/account/settings.json"],@[@"profile-page",@"https://x.com/settings/profile"]];
 for(NSArray *entry in cases){NSURLRequest *r=AccountReadProbe(source,entry[1]);if(!r)continue;
  NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),r,^(NSData *d,NSURLResponse *response,NSError *error){
   NSDictionary *summary=ResponseSummary(d,response,error);
   Log([NSString stringWithFormat:@"account-probe case=%@ status=%@ errors=%@ codes=%@ outcome=%@",entry[0],summary[@"status"],summary[@"errors"],summary[@"codes"],summary[@"outcome"]]);
   if([entry[0]isEqual:@"profile-page"]&&d.length&&d.length<4*1024*1024){NSString *html=[[NSString alloc]initWithData:d encoding:NSUTF8StringEncoding];
    Log([NSString stringWithFormat:@"account-page metadata=%d animation=%d legacy_script=%d modern_entry=%d",[html containsString:@"twitter-site-verification"],[html containsString:@"loading-x-anim"],[html containsString:@"ondemand.s"],[html containsString:@"x-web"]]);
   }
  });[task resume];
 }
}
static void AccountProofRead(NSURLRequest *source){
 NSData *file=[NSData dataWithContentsOfFile:@"/tmp/te-public-header-proof.json"];
 NSDictionary *proof=(file.length&&file.length<4096)?[NSJSONSerialization JSONObjectWithData:file options:0 error:NULL]:nil;
 NSString *header=PublicReadProof(proof,NSDate.date.timeIntervalSince1970);
 static BOOL started=NO,waitingLogged=NO;
 pthread_mutex_lock(&LogLock);BOOL skip=started;BOOL waiting=!header&&!waitingLogged;if(waiting)waitingLogged=YES;if(header)started=YES;pthread_mutex_unlock(&LogLock);
 if(skip)return;if(!header){if(waiting)Log(@"account-proof waiting for fresh public GET-only header fixture");return;}
 NSMutableURLRequest *r=[AccountReadProbe(source,@"https://api.x.com/1.1/account/settings.json")mutableCopy];if(!r)return;
 [r setValue:header forHTTPHeaderField:@"x-client-transaction-id"];
 NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),r,^(NSData *d,NSURLResponse *response,NSError *error){
  NSDictionary *summary=ResponseSummary(d,response,error);
  Log([NSString stringWithFormat:@"account-proof case=web-api-x status=%@ errors=%@ codes=%@ outcome=%@",summary[@"status"],summary[@"errors"],summary[@"codes"],summary[@"outcome"]]);
 });[task resume];
}
