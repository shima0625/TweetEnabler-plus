static NSString *SafeEndpoint(NSURLRequest *r){
 if([@[@"caps.twitter.com",@"caps.x.com"]containsObject:r.URL.host.lowercaseString]&&[@[@"/v2/cards/create.json",@"/v2/capi/passthrough/1"]containsObject:r.URL.path])return r.URL.path;
 if([@[@"/live_pipeline/events",@"/1.1/live_pipeline/events",@"/1.1/live_pipeline/update_subscriptions",@"/i/api/1.1/live_pipeline/events",@"/i/api/1.1/live_pipeline/update_subscriptions"]containsObject:r.URL.path])return r.URL.path;
 NSString *contract=TESafeRESTContractEndpoint(r);if(contract)return contract;
 NSSet *fixed=[NSSet setWithArray:@[@"1.1",@"2",@"account",@"users",@"dm",@"statuses",@"search",@"media",@"notifications",@"help",@"friendships",@"favorites",@"application",@"blocks",@"mutes",@"lists",@"contacts",@"geo",@"collections",@"session",@"client_event",@"jot",@"i",@"api",@"saved_searches"]];
 NSMutableArray *parts=[NSMutableArray array];
 NSRegularExpression *endpoint=[NSRegularExpression regularExpressionWithPattern:@"^[a-z_]+\\.json$" options:0 error:NULL];
 for(NSString *p in r.URL.path.pathComponents){
  if([p isEqual:@"/"])continue;
  if([fixed containsObject:p]||[endpoint numberOfMatchesInString:p options:0 range:NSMakeRange(0,p.length)])[parts addObject:p];
  else [parts addObject:@":segment"];
 }return [@"/" stringByAppendingString:[parts componentsJoinedByString:@"/"]];
}
static NSDictionary *RequestVariables(NSURLRequest *r){
 if(r.HTTPBody.length){id b=[NSJSONSerialization JSONObjectWithData:r.HTTPBody options:0 error:NULL];if([b isKindOfClass:NSDictionary.class]&&[b[@"variables"] isKindOfClass:NSDictionary.class])return b[@"variables"];}
 NSURLComponents *u=[NSURLComponents componentsWithURL:r.URL resolvingAgainstBaseURL:NO];
 for(NSURLQueryItem *i in u.queryItems)if([i.name isEqual:@"variables"]){if(!i.value.length)return nil;id v=[NSJSONSerialization JSONObjectWithData:[i.value dataUsingEncoding:NSUTF8StringEncoding] options:0 error:NULL];return [v isKindOfClass:NSDictionary.class]?v:nil;}
 return nil;
}
static NSString *SafeMode(id value){
 if(![value isKindOfClass:NSString.class])return @"absent";
 return [@[@"Top",@"Latest",@"People",@"Photos",@"Videos",@"Media",@"top",@"live",@"recent",@"latest",@"people",@"user",@"users",@"image",@"images",@"photos",@"video",@"videos",@"news",@"broadcasts",@"periscope",@"typed_query",@"status",@"media",@"broadcast",@"live_video"]containsObject:value]?value:@"other";
}
static NSURLRequest *NormalizeLegacyGuide(NSURLRequest *r){
 if(![r.URL.scheme.lowercaseString isEqual:@"https"]||![@[@"api.twitter.com",@"api.x.com",@"x.com"]containsObject:r.URL.host.lowercaseString])return r;
 if(![@[@"/2/guide.json",@"/i/api/2/guide.json"]containsObject:r.URL.path]||![r.HTTPMethod isEqual:@"GET"])return r;
 NSURLComponents *url=[NSURLComponents componentsWithURL:r.URL resolvingAgainstBaseURL:NO];NSMutableDictionary *params=[NSMutableDictionary dictionary];
 for(NSURLQueryItem *i in url.queryItems)if(i.value)params[i.name]=i.value;
 NSString *category=params[@"tab_category"],*tab=nil;
 if([category isEqual:@"trends_tab"])tab=@"trending";
 else if([category isEqual:@"events_tab"])tab=@"for-you";
 else if([category isEqual:@"sc_category"])tab=@{@"1":@"news_unified",@"2":@"sports_unified",@"3":@"entertainment_unified",@"4":@"fun"}[params[@"sc_category_id"]?:@""];
 if(!tab)return r;
 NSMutableArray *items=[NSMutableArray array];
 for(NSURLQueryItem *i in url.queryItems)if(![@[@"tab_category",@"sc_category",@"sc_category_id",@"initial_tab_id",@"include_page_configuration",@"candidate_source"]containsObject:i.name])[items addObject:i];
 [items addObject:[NSURLQueryItem queryItemWithName:@"initial_tab_id" value:tab]];
 [items addObject:[NSURLQueryItem queryItemWithName:@"include_page_configuration" value:@"true"]];
 if([tab isEqual:@"trending"])[items addObject:[NSURLQueryItem queryItemWithName:@"candidate_source" value:@"trends"]];
 url.queryItems=items;if(!url.URL)return r;NSMutableURLRequest *out=[r mutableCopy];out.URL=url.URL;return out;
}
static NSURLRequest *NormalizeLegacySearch(NSURLRequest *r){
 if(![r.URL.scheme.lowercaseString isEqual:@"https"]||![@[@"api.twitter.com",@"api.x.com",@"x.com"]containsObject:r.URL.host.lowercaseString])return r;
 if(![@[@"/2/search/adaptive.json",@"/i/api/2/search/adaptive.json"]containsObject:r.URL.path])return r;
 NSURLComponents *u=[NSURLComponents componentsWithURL:r.URL resolvingAgainstBaseURL:NO];
 NSString *filter=nil,*query=nil;for(NSURLQueryItem *i in u.queryItems){if([i.name isEqual:@"result_filter"])filter=i.value.lowercaseString;if([i.name isEqual:@"q"])query=i.value;}
 NSString *mode=@{@"user":@"people",@"image":@"photos",@"video":@"videos",@"news":@"top",@"periscope":@"top"}[filter?:@""];
 if(!mode)return r;
 NSString *suffix=[filter isEqual:@"news"]?@" filter:links":[filter isEqual:@"periscope"]?@" (url:x.com/i/broadcasts OR url:twitter.com/i/broadcasts)":nil;
 if(suffix&&query.length&&![query hasSuffix:suffix])query=[NSString stringWithFormat:@"(%@)%@",query,suffix];
 NSMutableArray *items=[NSMutableArray array];
 for(NSURLQueryItem *i in u.queryItems){
  if([@[@"f",@"tweet_search_mode",@"result_type"]containsObject:i.name])continue;
  [items addObject:[i.name isEqual:@"q"]?[NSURLQueryItem queryItemWithName:@"q" value:query]:i];
 }
 [items addObject:[NSURLQueryItem queryItemWithName:@"tweet_search_mode" value:mode]];
 [items addObject:[NSURLQueryItem queryItemWithName:@"f" value:mode]];
 u.queryItems=items;if(!u.URL)return r;
 NSMutableURLRequest *out=[r mutableCopy];out.URL=u.URL;return out;
}
static void LegacySearchDiagnostic(NSURLRequest *r){
 if([NSURLProtocol propertyForKey:AppliedKey inRequest:r])return;
 if(![@[@"api.twitter.com",@"api.x.com",@"x.com"]containsObject:r.URL.host.lowercaseString])return;
 if(![r.URL.path containsString:@"/search/"])return;
 NSMutableDictionary *p=[NSMutableDictionary dictionary];
 for(NSURLQueryItem *i in [NSURLComponents componentsWithURL:r.URL resolvingAgainstBaseURL:NO].queryItems)if(i.value)p[i.name]=i.value;
 NSMutableArray *modules=[NSMutableArray array];for(NSString *v in [p[@"modules"]componentsSeparatedByString:@","])[modules addObject:SafeMode(v)];
 NSMutableArray *keys=[NSMutableArray array];
 NSRegularExpression *keyPattern=[NSRegularExpression regularExpressionWithPattern:@"^[a-z_]{1,48}$" options:0 error:NULL];
 for(NSString *key in p)if([keyPattern numberOfMatchesInString:key options:0 range:NSMakeRange(0,key.length)])[keys addObject:key];
 [keys sortUsingSelector:@selector(compare:)];
 NSMutableArray *operators=[NSMutableArray array];
 NSString *query=p[@"q"]?:p[@"query"]?:@"";
 for(NSString *token in @[@"filter:images",@"filter:videos",@"filter:news",@"filter:links",@"filter:periscope",@"filter:broadcasts",@"filter:live",@"filter:media"])
  if([[query componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]containsObject:token])[operators addObject:token];
 Log([NSString stringWithFormat:@"legacy-search keys=%@ operators=%@ result_filter=%@ filters=%@",[keys componentsJoinedByString:@","],[operators componentsJoinedByString:@","],SafeMode(p[@"result_filter"]),SafeMode(p[@"filters"])]);
 Log([NSString stringWithFormat:@"legacy-search f=%@ mode=%@ tweet_search_mode=%@ result_type=%@ modules=%@ filter=%@ search_type=%@ endpoint=%@",SafeMode(p[@"f"]),SafeMode(p[@"mode"]),SafeMode(p[@"tweet_search_mode"]),SafeMode(p[@"result_type"]),modules.count?[modules componentsJoinedByString:@","]:@"absent",SafeMode(p[@"filter"]),SafeMode(p[@"search_type"]),SafeEndpoint(r)]);
}
static void CountSearchObjects(id obj,NSUInteger *tweets,NSUInteger *users,NSUInteger *photos,NSUInteger *videos,NSUInteger depth){
 if(depth>35)return;
 if([obj isKindOfClass:NSDictionary.class]){
  NSString *type=obj[@"__typename"];
  if([type isEqual:@"Tweet"])(*tweets)++;
  if([type isEqual:@"User"])(*users)++;
  if([obj[@"type"]isEqual:@"photo"]&&obj[@"media_url_https"])(*photos)++;
  if(([obj[@"type"]isEqual:@"video"]||[obj[@"type"]isEqual:@"animated_gif"])&&obj[@"video_info"])(*videos)++;
  for(id k in obj)CountSearchObjects(obj[k],tweets,users,photos,videos,depth+1);
 }else if([obj isKindOfClass:NSArray.class])for(id item in obj)CountSearchObjects(item,tweets,users,photos,videos,depth+1);
}
