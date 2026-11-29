// Official media public_metrics.view_count, distinct from tweet impressions.
// https://docs.x.com/x-api/fundamentals/data-dictionary#media
static NSMutableURLRequest *TEV2VideoReadRequest(NSURLRequest *source,NSString *ident){
 NSMutableURLRequest *read=[TEMediaStatsReadRequest(source,ident)mutableCopy];if(!read)return nil;
 NSURLComponents *url=[NSURLComponents componentsWithURL:read.URL resolvingAgainstBaseURL:NO];url.path=[@"/2/tweets/" stringByAppendingString:ident];
 url.queryItems=@[[NSURLQueryItem queryItemWithName:@"expansions" value:@"attachments.media_keys"],[NSURLQueryItem queryItemWithName:@"tweet.fields" value:@"attachments"],[NSURLQueryItem queryItemWithName:@"media.fields" value:@"media_key,type,preview_image_url,public_metrics"]];
 read.URL=url.URL;NSString *header=TEAutomaticClientHeader(read);if(!header)return nil;[read setValue:header forHTTPHeaderField:@"x-client-transaction-id"];return read;
}
static NSUInteger TEAbsorbV2VideoMetrics(id obj,NSString *ident){
 if(![obj isKindOfClass:NSDictionary.class]||![obj[@"data"]isKindOfClass:NSDictionary.class])return 0;
 NSDictionary *tweet=obj[@"data"];if(![tweet[@"id"]isEqual:ident])return 0;
 NSDictionary *attachments=[tweet[@"attachments"]isKindOfClass:NSDictionary.class]?tweet[@"attachments"]:nil;
 NSArray *keys=[attachments[@"media_keys"]isKindOfClass:NSArray.class]?attachments[@"media_keys"]:nil;
 NSDictionary *includes=[obj[@"includes"]isKindOfClass:NSDictionary.class]?obj[@"includes"]:nil;
 NSArray *media=[includes[@"media"]isKindOfClass:NSArray.class]?includes[@"media"]:nil;NSUInteger found=0;
 for(id item in media){if(![item isKindOfClass:NSDictionary.class]||![item[@"type"]isEqual:@"video"]||![item[@"media_key"]isKindOfClass:NSString.class]||![keys containsObject:item[@"media_key"]])continue;
  NSDictionary *metrics=[item[@"public_metrics"]isKindOfClass:NSDictionary.class]?item[@"public_metrics"]:nil;NSNumber *count=TEUnsignedCount(metrics[@"view_count"]);NSString *poster=TEVideoPosterKey(item[@"preview_image_url"]);
  if(count&&poster){TEStoreVideoCount(poster,count);found++;}
 }return found;
}
#ifndef TE_TEST_BUILD
static void TEProbeV2VideoMetrics(NSURLRequest *source,id obj){
 NSString *ident=TEFirstVideoTweet(obj,0);if(!ident)return;NSURLRequest *read=TEV2VideoReadRequest(source,ident);if(!read)return;
 static BOOL started=NO;pthread_mutex_lock(&TEVideoLock);BOOL skip=started;started=YES;pthread_mutex_unlock(&TEVideoLock);if(skip)return;
 NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),read,^(NSData *data,NSURLResponse *response,NSError *error){
  NSDictionary *summary=ResponseSummary(data,response,error);id value=(data.length&&data.length<2*1024*1024)?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;
  NSUInteger count=([summary[@"status"]integerValue]==200&&![summary[@"errors"]unsignedIntegerValue])?TEAbsorbV2VideoMetrics(value,ident):0;
  Log([NSString stringWithFormat:@"media-v2-probe status=%@ errors=%@ metrics=%lu outcome=%@",summary[@"status"],summary[@"errors"],(unsigned long)count,summary[@"outcome"]]);
 });[task resume];
}
#endif
