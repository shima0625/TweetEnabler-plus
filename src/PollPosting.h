// Preserve a poll attachment across the original legacy-POST -> protocol GET
// rewrite. The URI travels as a request property, never as shared global state.
static NSString *const TEPollURIKey=@"TEShimaSelectedPollCardURI";
static BOOL TEValidPollURI(id uri){if(![uri isKindOfClass:NSString.class]||![uri hasPrefix:@"card://"]||[uri length]>40)return NO;NSString *ident=[uri substringFromIndex:7];return ident.length&&[ident rangeOfCharacterFromSet:[[NSCharacterSet characterSetWithCharactersInString:@"0123456789"]invertedSet]].location==NSNotFound;}
static NSString *TEPollURIFromForm(NSString *form,BOOL *present){
 if(present)*present=NO;
 if(!form.length||form.length>256*1024)return nil;NSString *found=nil;
 for(NSString *part in [form componentsSeparatedByString:@"&"]){NSRange split=[part rangeOfString:@"="];if(split.location==NSNotFound)continue;NSString *key=[[part substringToIndex:split.location]stringByRemovingPercentEncoding];if(![key isEqual:@"card_uri"])continue;if(present)*present=YES;NSString *value=[[[part substringFromIndex:split.location+1]stringByReplacingOccurrencesOfString:@"+" withString:@" "]stringByRemovingPercentEncoding];if(!TEValidPollURI(value)||(found&&![found isEqual:value]))return nil;found=value;}return found;
}
static NSURLRequest *TEMarkLegacyPoll(NSURLRequest *source,NSData *bodyHint){
 if(![source.URL.scheme isEqual:@"https"]||![@[@"x.com",@"api.twitter.com",@"api.x.com"]containsObject:source.URL.host.lowercaseString]||![source.HTTPMethod isEqual:@"POST"]||![@[@"/1.1/statuses/update.json",@"/i/api/1.1/statuses/update.json"]containsObject:source.URL.path]||source.HTTPBodyStream)return source;
 NSData *body=source.HTTPBody?:bodyHint;BOOL present=NO;NSString *uri=TEPollURIFromForm(source.URL.query,&present);if((present&&!uri)||body.length>256*1024)return source;
 if(body.length){NSString *content=[source valueForHTTPHeaderField:@"Content-Type"];if(content.length&&![content.lowercaseString hasPrefix:@"application/x-www-form-urlencoded"])return source;NSString *form=[[NSString alloc]initWithData:body encoding:NSUTF8StringEncoding];if(!form)return source;BOOL bodyPresent=NO;NSString *candidate=TEPollURIFromForm(form,&bodyPresent);if(bodyPresent&&!candidate)return source;if(candidate){if(uri&&![uri isEqual:candidate])return source;uri=candidate;}}
 if(!uri)return source;NSMutableURLRequest *out=[source mutableCopy];[NSURLProtocol setProperty:uri forKey:TEPollURIKey inRequest:out];return out;
}
static NSURLRequest *TEAugmentPollPost(NSURLRequest *source){
 if(!source)return nil;
 NSString *uri=[NSURLProtocol propertyForKey:TEPollURIKey inRequest:source];if(!TEValidPollURI(uri)||source.HTTPBodyStream||![source.URL.scheme isEqual:@"https"]||![@[@"x.com",@"api.twitter.com",@"api.x.com"]containsObject:source.URL.host.lowercaseString]||![@[@"CreateTweet",@"CreateNoteTweet"]containsObject:source.URL.path.lastPathComponent]||![@[@"GET",@"POST"]containsObject:source.HTTPMethod])return source;
 NSDictionary *variables=RequestVariables(source);if(![variables[@"tweet_text"]isKindOfClass:NSString.class]||variables[@"card_uri"])return source;
 NSMutableDictionary *updated=[variables mutableCopy];updated[@"card_uri"]=uri;NSMutableURLRequest *out=[source mutableCopy];
 if([source.HTTPMethod isEqual:@"POST"]){if(!source.HTTPBody.length||source.HTTPBody.length>1024*1024)return source;id body=[NSJSONSerialization JSONObjectWithData:source.HTTPBody options:0 error:NULL];if(![body isKindOfClass:NSDictionary.class])return source;NSMutableDictionary *payload=[body mutableCopy];payload[@"variables"]=updated;NSData *encoded=[NSJSONSerialization dataWithJSONObject:payload options:0 error:NULL];if(!encoded)return source;out.HTTPBody=encoded;[out setValue:nil forHTTPHeaderField:@"Content-Length"];
 }else{NSURLComponents *url=[NSURLComponents componentsWithURL:source.URL resolvingAgainstBaseURL:NO];NSMutableArray *items=[NSMutableArray array];NSData *encoded=[NSJSONSerialization dataWithJSONObject:updated options:0 error:NULL];if(!encoded)return source;BOOL replaced=NO;for(NSURLQueryItem *item in url.queryItems){if([item.name isEqual:@"variables"]){[items addObject:[NSURLQueryItem queryItemWithName:item.name value:[[NSString alloc]initWithData:encoded encoding:NSUTF8StringEncoding]]];replaced=YES;}else [items addObject:item];}if(!replaced)return source;url.queryItems=items;if(!url.URL)return source;out.URL=url.URL;}
 Log(@"poll-post selected card_uri restored");return out;
}
static NSURLRequest *(*TEOriginalProtocolRequest)(id,SEL);
static const char TEPollAdaptedRequestKey;
static NSURLRequest *TEPollProtocolRequest(id self,SEL command){NSURLRequest *cached=objc_getAssociatedObject(self,&TEPollAdaptedRequestKey);if(cached)return cached;NSURLRequest *source=TEOriginalProtocolRequest(self,command);NSURLRequest *out=TEAugmentPollPost(source);if(out!=source)objc_setAssociatedObject(self,&TEPollAdaptedRequestKey,out,OBJC_ASSOCIATION_RETAIN_NONATOMIC);return out;}
#ifndef TE_TEST_BUILD
static void TEInstallPollPostBridge(void){Class protocol=objc_lookUpClass("TETweetProtocol");SEL selector=sel_registerName("request");Method method=protocol?class_getInstanceMethod(protocol,selector):NULL;char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));if(method&&type[0]=='@'&&method_getNumberOfArguments(method)==2)MSHookMessageEx(protocol,selector,(IMP)TEPollProtocolRequest,(IMP *)&TEOriginalProtocolRequest);}
#endif
