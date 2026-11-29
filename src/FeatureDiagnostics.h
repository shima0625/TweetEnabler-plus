// Diagnostic summaries contain schema names and aggregate counts, never content.
static id SchemaShape(id value,NSUInteger depth){
 if(depth>9)return @"depth-limit";
 if([value isKindOfClass:NSDictionary.class]){
  NSMutableDictionary *out=[NSMutableDictionary dictionary];NSArray *keys=[[value allKeys]sortedArrayUsingSelector:@selector(compare:)];NSUInteger kept=0;
  NSCharacterSet *bad=[[NSCharacterSet characterSetWithCharactersInString:@"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_"]invertedSet];
  for(id key in keys){
   if(![key isKindOfClass:NSString.class])continue;
   NSString *name=([key length]<60&&[key rangeOfCharacterFromSet:bad].location==NSNotFound)?key:@"redacted_map_key";
   if(out[name])continue;out[name]=SchemaShape(value[key],depth+1);if(++kept==20)break;
  }return out;
 }
 if([value isKindOfClass:NSArray.class]){NSMutableArray *items=[NSMutableArray array];for(NSUInteger i=0;i<MIN((NSUInteger)3,[value count]);i++)[items addObject:SchemaShape(value[i],depth+1)];return items;}
 if([value isKindOfClass:NSNumber.class])return @0;
 return @"value-redacted";
}
static NSUInteger TrendCount(id value,NSUInteger depth){
 if(depth>35)return 0;NSUInteger count=0;
 if([value isKindOfClass:NSDictionary.class]){if([value[@"trend"]isKindOfClass:NSDictionary.class])count++;for(id key in value)count+=TrendCount(value[key],depth+1);}
 else if([value isKindOfClass:NSArray.class])for(id item in value)count+=TrendCount(item,depth+1);
 return count;
}
static void CompareGuideRead(NSURLRequest *original,NSURLRequest *native){
 if(![original.URL.host isEqual:@"x.com"]||![original.URL.path isEqual:@"/i/api/2/guide.json"]||![original.HTTPMethod isEqual:@"GET"])return;
 static BOOL started=NO;pthread_mutex_lock(&LogLock);BOOL skip=started;started=YES;pthread_mutex_unlock(&LogLock);if(skip)return;
 NSMutableURLRequest *probe=[NormalizeLegacyGuide(original)mutableCopy];[probe setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];[NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:probe];
 NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),probe,^(NSData *data,NSURLResponse *response,NSError *error){
  NSDictionary *summary=ResponseSummary(data,response,error);id obj=(data.length&&data.length<4*1024*1024)?[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL]:nil;
  Log([NSString stringWithFormat:@"guide-compare route=original status=%@ errors=%@ codes=%@ trends=%lu",summary[@"status"],summary[@"errors"],summary[@"codes"],(unsigned long)TrendCount(obj,0)]);
  if(obj){NSData *shape=[NSJSONSerialization dataWithJSONObject:SchemaShape(obj,0) options:0 error:NULL];if(shape.length<24000)Log([@"guide-compare-shape " stringByAppendingString:[[NSString alloc]initWithData:shape encoding:NSUTF8StringEncoding]]);}
 });[task resume];
}
static void ProfileRequestDiagnostic(NSURLRequest *r){
 if(![@[@"api.twitter.com",@"api.x.com",@"x.com"]containsObject:r.URL.host.lowercaseString])return;
 if(![r.URL.path containsString:@"/account/update_profile"]&&![r.URL.path containsString:@"/account/update_profile_image"]&&![r.URL.path containsString:@"/account/update_profile_banner"])return;
 NSMutableSet *fields=[NSMutableSet set];NSString *format=@"empty";
 id json=r.HTTPBody.length?[NSJSONSerialization JSONObjectWithData:r.HTTPBody options:0 error:NULL]:nil;
 NSArray *allowed=@[@"name",@"description",@"url",@"location",@"image",@"banner",@"skip_status",@"include_entities"];
 if([json isKindOfClass:NSDictionary.class]){format=@"json";for(NSString *key in allowed)if(json[key])[fields addObject:key];}
 else if(r.HTTPBody.length){format=@"other";NSString *body=[[NSString alloc]initWithData:r.HTTPBody encoding:NSUTF8StringEncoding];
  if([[r valueForHTTPHeaderField:@"Content-Type"]hasPrefix:@"application/x-www-form-urlencoded"]){format=@"form";for(NSString *part in [body componentsSeparatedByString:@"&"]){NSString *key=[[[part componentsSeparatedByString:@"="]firstObject]stringByRemovingPercentEncoding];if([allowed containsObject:key])[fields addObject:key];}}
 }
 Log([NSString stringWithFormat:@"profile-request endpoint=%@ method=%@ bytes=%lu stream=%d format=%@ fields=%@",SafeEndpoint(r),r.HTTPMethod,(unsigned long)r.HTTPBody.length,r.HTTPBodyStream!=nil,format,[[[fields allObjects]sortedArrayUsingSelector:@selector(compare:)]componentsJoinedByString:@","]]);
}
static NSArray *SchemaKeys(id value){
 if(![value isKindOfClass:NSDictionary.class])return @[];
 NSMutableArray *out=[NSMutableArray array];
 NSCharacterSet *bad=[[NSCharacterSet characterSetWithCharactersInString:@"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_"]invertedSet];
 for(id key in value)if([key isKindOfClass:NSString.class]&&[key length]<60&&[key rangeOfCharacterFromSet:bad].location==NSNotFound)[out addObject:key];
 return [out sortedArrayUsingSelector:@selector(compare:)];
}
static void VideoSchema(id value,NSMutableSet *schemas,NSUInteger depth){
 if(depth>35)return;
 if([value isKindOfClass:NSDictionary.class]){
  if([value[@"type"]isEqual:@"video"]||[value[@"type"]isEqual:@"animated_gif"]){
   NSString *schema=[NSString stringWithFormat:@"media=%@ video_info=%@ ext=%@ stats=%@",[SchemaKeys(value)componentsJoinedByString:@","],[SchemaKeys(value[@"video_info"])componentsJoinedByString:@","],[SchemaKeys(value[@"ext"])componentsJoinedByString:@","],[SchemaKeys(value[@"mediaStats"])componentsJoinedByString:@","]];
   [schemas addObject:schema];
   id result=[value[@"media_results"]isKindOfClass:NSDictionary.class]?value[@"media_results"][@"result"]:nil;
   if([result isKindOfClass:NSDictionary.class]){
    [schemas addObject:[NSString stringWithFormat:@"result=%@ info=%@ stats=%@",[SchemaKeys(result)componentsJoinedByString:@","],[SchemaKeys(result[@"media_info"])componentsJoinedByString:@","],[SchemaKeys(result[@"media_stats"])componentsJoinedByString:@","]]];
   }
  }
  for(id key in value)VideoSchema(value[key],schemas,depth+1);
 }else if([value isKindOfClass:NSArray.class])for(id item in value)VideoSchema(item,schemas,depth+1);
}
static NSURLRequest *SearchProbe(NSURLRequest *request,NSString *query){
 NSMutableDictionary *vars=[RequestVariables(request)mutableCopy];if(!vars)return nil;
 vars[@"rawQuery"]=query;vars[@"product"]=@"Top";vars[@"count"]=@10;[vars removeObjectForKey:@"cursor"];
 NSData *data=[NSJSONSerialization dataWithJSONObject:vars options:0 error:NULL];if(!data)return nil;
 NSMutableURLRequest *out=[request mutableCopy];
 if([request.HTTPMethod isEqual:@"GET"]){
  NSURLComponents *u=[NSURLComponents componentsWithURL:request.URL resolvingAgainstBaseURL:NO];NSMutableArray *items=[NSMutableArray array];
  for(NSURLQueryItem *item in u.queryItems)[items addObject:[item.name isEqual:@"variables"]?[NSURLQueryItem queryItemWithName:@"variables" value:[[NSString alloc]initWithData:data encoding:NSUTF8StringEncoding]]:item];
  u.queryItems=items;out.URL=u.URL;
 }else return nil;
 [NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:out];return out;
}
static void SearchCategoryProbes(NSURLRequest *request){
 static BOOL started=NO;pthread_mutex_lock(&LogLock);BOOL skip=started;started=YES;pthread_mutex_unlock(&LogLock);if(skip)return;
 NSArray *cases=@[@[@"news-operator",@"ニュース filter:news"],@[@"news-links",@"ニュース filter:links"],@[@"live-operator",@"live filter:periscope"],@[@"live-url",@"live (url:x.com/i/broadcasts OR url:twitter.com/i/broadcasts)"]];
 // Four fixed, read-only comparisons once per process; no user query copied.
 for(NSArray *entry in cases){NSURLRequest *probe=SearchProbe(request,entry[1]);if(!probe)continue;
  NSURLSessionDataTask *task=OrigDataCompletion(NSURLSession.sharedSession,@selector(dataTaskWithRequest:completionHandler:),probe,^(NSData *d,NSURLResponse *r,NSError *e){
   NSDictionary *summary=ResponseSummary(d,r,e);NSUInteger t=0,u=0,p=0,v=0;
   id obj=(d.length&&d.length<4*1024*1024)?[NSJSONSerialization JSONObjectWithData:d options:0 error:NULL]:nil;CountSearchObjects(obj,&t,&u,&p,&v,0);
   Log([NSString stringWithFormat:@"category-probe case=%@ status=%@ errors=%@ tweets=%lu",entry[0],summary[@"status"],summary[@"errors"],(unsigned long)t]);
  });[task resume];
 }
}
