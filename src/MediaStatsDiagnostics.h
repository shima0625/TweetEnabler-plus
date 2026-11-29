// One bounded read-only comparison. No IDs, counts, content or credentials logged.
static BOOL TEMediaNumericID(id value){
 if(![value isKindOfClass:NSString.class]||![value length]||[value length]>24)return NO;
 return [value rangeOfCharacterFromSet:[[NSCharacterSet characterSetWithCharactersInString:@"0123456789"]invertedSet]].location==NSNotFound;
}
static NSString *TEFirstVideoTweet(id value,NSUInteger depth){
 if(depth>35)return nil;
 if([value isKindOfClass:NSDictionary.class]){
  NSDictionary *legacy=[value[@"legacy"]isKindOfClass:NSDictionary.class]?value[@"legacy"]:value;
  id entities=[legacy[@"extended_entities"]isKindOfClass:NSDictionary.class]?legacy[@"extended_entities"]:nil;
  id media=[entities[@"media"]isKindOfClass:NSArray.class]?entities[@"media"]:nil;
  id ident=TEMediaNumericID(legacy[@"id_str"])?legacy[@"id_str"]:value[@"rest_id"];
  if(TEMediaNumericID(ident))for(id item in media)if([item isKindOfClass:NSDictionary.class]&&[item[@"type"]isEqual:@"video"])return ident;
  for(id key in value){NSString *found=TEFirstVideoTweet(value[key],depth+1);if(found)return found;}
 }else if([value isKindOfClass:NSArray.class])for(id item in value){NSString *found=TEFirstVideoTweet(item,depth+1);if(found)return found;}
 return nil;
}
static NSURLRequest *TEMediaStatsReadRequest(NSURLRequest *source,NSString *ident){
 BOOL native=[source.URL.host isEqual:@"api.x.com"]&&[source.URL.path hasPrefix:@"/graphql/"];
 BOOL web=[source.URL.host isEqual:@"x.com"]&&[source.URL.path hasPrefix:@"/i/api/graphql/"];
 if(!TEMediaNumericID(ident)||![source.HTTPMethod isEqual:@"GET"]||![source.URL.scheme.lowercaseString isEqual:@"https"]||!(native||web)||!SessionCookie(source))return nil;
 NSURLComponents *url=[NSURLComponents componentsWithString:[NSString stringWithFormat:@"https://api.x.com/1.1/statuses/show/%@.json",ident]];
 url.queryItems=@[[NSURLQueryItem queryItemWithName:@"tweet_mode" value:@"extended"],[NSURLQueryItem queryItemWithName:@"include_entities" value:@"true"],[NSURLQueryItem queryItemWithName:@"ext" value:@"altText,mediaRestrictions,mediaStats,voiceInfo"]];
 NSMutableURLRequest *out=[source mutableCopy];out.URL=url.URL;out.HTTPBody=nil;out.HTTPBodyStream=nil;out.timeoutInterval=15;
 [out setValue:nil forHTTPHeaderField:@"Content-Length"];[out setValue:nil forHTTPHeaderField:@"Content-Type"];
 [out setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];
 [NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:out];return out;
}
static NSMutableURLRequest *TEPublicMediaReadRequest(NSString *ident){
 if(!TEMediaNumericID(ident))return nil;
 NSURLComponents *url=[NSURLComponents componentsWithString:@"https://cdn.syndication.twimg.com/tweet-result"];
 url.queryItems=@[[NSURLQueryItem queryItemWithName:@"id" value:ident],[NSURLQueryItem queryItemWithName:@"lang" value:@"en"],[NSURLQueryItem queryItemWithName:@"token" value:@"0"]];
 NSMutableURLRequest *probe=[NSMutableURLRequest requestWithURL:url.URL cachePolicy:NSURLRequestReloadIgnoringLocalCacheData timeoutInterval:20];
 probe.HTTPShouldHandleCookies=NO;[probe setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];[NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:probe];return probe;
}
static void TECountVideoStats(id value,NSUInteger *videos,NSUInteger *stats,NSUInteger depth){
 if(depth>35)return;
 if([value isKindOfClass:NSDictionary.class]){
  if([value[@"type"]isEqual:@"video"]){
   (*videos)++;id ext=[value[@"ext"]isKindOfClass:NSDictionary.class]?value[@"ext"]:nil;
   id media=[ext[@"mediaStats"]isKindOfClass:NSDictionary.class]?ext[@"mediaStats"]:nil;
   id result=[media[@"r"]isKindOfClass:NSDictionary.class]?media[@"r"]:nil;
   id ok=[result[@"ok"]isKindOfClass:NSDictionary.class]?result[@"ok"]:nil;
   if([ok[@"viewCount"]isKindOfClass:NSNumber.class]||([ok[@"viewCount"]isKindOfClass:NSString.class]&&TEMediaNumericID(ok[@"viewCount"]))) (*stats)++;
  }
  for(id key in value)TECountVideoStats(value[key],videos,stats,depth+1);
 }else if([value isKindOfClass:NSArray.class])for(id item in value)TECountVideoStats(item,videos,stats,depth+1);
}
static void TEAbsorbNativeVideoStats(id value,NSUInteger depth);
#ifndef TE_TEST_BUILD
static void TEComparePublicVideoStats(id obj){
 NSString *ident=TEFirstVideoTweet(obj,0);if(!ident)return;
 static BOOL started=NO;pthread_mutex_lock(&LogLock);BOOL skip=started;started=YES;pthread_mutex_unlock(&LogLock);if(skip)return;
 NSMutableURLRequest *probe=TEPublicMediaReadRequest(ident);if(!probe)return;
 NSURLSessionConfiguration *config=[NSURLSessionConfiguration ephemeralSessionConfiguration];config.HTTPCookieStorage=nil;config.HTTPShouldSetCookies=NO;config.HTTPAdditionalHeaders=@{};
 NSURLSession *session=[NSURLSession sessionWithConfiguration:config];
 NSURLSessionDataTask *task=OrigDataCompletion(session,@selector(dataTaskWithRequest:completionHandler:),probe,^(NSData *data,NSURLResponse *response,NSError *error){
  NSDictionary *summary=ResponseSummary(data,response,error);id result=(data.length&&data.length<2*1024*1024)?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;
  Log([NSString stringWithFormat:@"public-media-probe status=%@ errors=%@ outcome=%@ keys=%@",summary[@"status"],summary[@"errors"],summary[@"outcome"],[SchemaKeys(result)componentsJoinedByString:@","]]);
  if([result isKindOfClass:NSDictionary.class]){
   id video=result[@"video"];
   Log([NSString stringWithFormat:@"public-media-probe video-keys=%@ media-details=%lu",[SchemaKeys(video)componentsJoinedByString:@","],(unsigned long)([result[@"mediaDetails"]isKindOfClass:NSArray.class]?[result[@"mediaDetails"]count]:0)]);
   if([result[@"mediaDetails"]isKindOfClass:NSArray.class]){
    NSMutableSet *shapes=[NSMutableSet set];VideoSchema(result[@"mediaDetails"],shapes,0);for(NSString *shape in shapes)Log([@"public-media-schema " stringByAppendingString:shape]);
   }
  }
  [session finishTasksAndInvalidate];
 });[task resume];
}
static void TECompareVideoStats(NSURLRequest *request,id obj){
 if(!TEClientHeaderReady())return;
 NSString *ident=TEFirstVideoTweet(obj,0);if(!ident)return;
 NSMutableURLRequest *probe=[TEMediaStatsReadRequest(request,ident)mutableCopy];if(!probe)return;
 NSString *header=TEAutomaticClientHeader(probe);if(!header)return;[probe setValue:header forHTTPHeaderField:@"x-client-transaction-id"];
 static BOOL started=NO;pthread_mutex_lock(&LogLock);BOOL skip=started;started=YES;pthread_mutex_unlock(&LogLock);if(skip)return;
 NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),probe,^(NSData *data,NSURLResponse *response,NSError *error){
  NSDictionary *summary=ResponseSummary(data,response,error);
  id result=(data.length&&data.length<4*1024*1024)?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;
  NSUInteger videos=0,stats=0;TECountVideoStats(result,&videos,&stats,0);
  if([summary[@"status"]integerValue]==200&&[result isKindOfClass:NSDictionary.class]&&[result[@"id_str"]isEqual:ident])TEAbsorbNativeVideoStats(result,0);
  Log([NSString stringWithFormat:@"media-stats-probe route=verified-legacy-id-path status=%@ errors=%@ codes=%@ outcome=%@ videos=%lu with-valid-stats=%lu",summary[@"status"],summary[@"errors"],summary[@"codes"],summary[@"outcome"],(unsigned long)videos,(unsigned long)stats]);
 });[task resume];
}
#endif
