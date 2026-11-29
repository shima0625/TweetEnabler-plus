// Public video metadata protocol also documented by arraypress/swift-x-metadata.
// Keep the server's abbreviated video count as text; never turn it into an exact integer.
static BOOL TEVideoConfigPostID(id value){return TEMediaNumericID(value)&&[value length]<=20&&[value characterAtIndex:0]!='0';}
static NSString *TEVideoConfigPosterKey(id value){NSString *key=TEVideoPosterKey(value);for(NSString *size in @[@":small",@":medium",@":large",@":orig",@":thumb"]){if([key hasSuffix:size])return [key substringToIndex:key.length-size.length];}return key;}
static NSString *TEVideoConfigDisplayValue(id value){
 if([value isKindOfClass:NSNumber.class]){if(CFGetTypeID((__bridge CFTypeRef)value)==CFBooleanGetTypeID())return nil;value=[value stringValue];}
 if(![value isKindOfClass:NSString.class]||![value length]||[value length]>32)return nil;
 static NSRegularExpression *pattern;static dispatch_once_t once;dispatch_once(&once,^{pattern=[NSRegularExpression regularExpressionWithPattern:@"^[0-9]+(?:[.,][0-9]+)*(?:[KMBkmb]|万|億|兆)?$" options:0 error:NULL];});
 return [pattern numberOfMatchesInString:value options:0 range:NSMakeRange(0,[value length])]==1?value:nil;
}
static NSString *TEVideoConfigCount(id value,NSString *post,NSString *poster){
 if(![value isKindOfClass:NSDictionary.class]||!TEVideoConfigPostID(post)||!TEVideoConfigPosterKey(poster))return nil;
 NSDictionary *track=[value[@"track"]isKindOfClass:NSDictionary.class]?value[@"track"]:nil;if(!track)return nil;
 if(![TEVideoConfigPosterKey(value[@"posterImage"])isEqual:TEVideoConfigPosterKey(poster)])return nil;
 NSURLComponents *expanded=[track[@"expandedUrl"]isKindOfClass:NSString.class]?[NSURLComponents componentsWithString:track[@"expandedUrl"]]:nil;
 if(![expanded.scheme isEqual:@"https"]||![@[@"twitter.com",@"www.twitter.com",@"x.com",@"www.x.com"]containsObject:expanded.host.lowercaseString]||expanded.user.length||expanded.password.length)return nil;
 NSArray *parts=expanded.path.pathComponents;BOOL matched=NO;for(NSUInteger i=0;i+1<parts.count;i++)if([@[@"status",@"statuses"]containsObject:parts[i]]&&[parts[i+1]isEqual:post]){matched=YES;break;}if(!matched)return nil;
 NSURLComponents *playback=[track[@"playbackUrl"]isKindOfClass:NSString.class]?[NSURLComponents componentsWithString:track[@"playbackUrl"]]:nil;
 if(![playback.scheme isEqual:@"https"]||![playback.host.lowercaseString isEqual:@"video.twimg.com"]||playback.user.length||playback.password.length)return nil;
 return TEVideoConfigDisplayValue(track[@"viewCount"]);
}
static NSString *TEVideoConfigLocalizedText(NSString *value,NSString *plural,NSString *singular){
 value=TEVideoConfigDisplayValue(value);if(!value)return nil;if([value isEqual:@"1"]&&singular.length&&![singular isEqual:@"VIDEO_VIEW_COUNT_SINGULAR"])return singular;
 if([plural containsString:@"%1$@"])return [plural stringByReplacingOccurrencesOfString:@"%1$@" withString:value];
 if([plural containsString:@"%@"])return [plural stringByReplacingOccurrencesOfString:@"%@" withString:value];return value;
}
// Compare only a conservative lower bound for native display eligibility.
// The abbreviated server value is never installed as an exact model count.
static BOOL TEVideoConfigMeetsThreshold(NSString *value,unsigned long long threshold){
 value=TEVideoConfigDisplayValue(value);if(!value)return NO;
 NSDictionary *units=@{@"K":@1000,@"M":@1000000,@"B":@1000000000,@"万":@10000,@"億":@100000000,@"兆":@1000000000000ULL};
 NSString *suffix=[value substringFromIndex:value.length-1];NSNumber *unit=units[suffix.uppercaseString];NSString *mantissa=unit?[value substringToIndex:value.length-1]:value;
 NSRegularExpression *number=[NSRegularExpression regularExpressionWithPattern:@"^[0-9]+(?:\\.[0-9]+)?$" options:0 error:NULL];if(![number numberOfMatchesInString:mantissa options:0 range:NSMakeRange(0,mantissa.length)])return NO;
 NSDecimalNumber *bound=[NSDecimalNumber decimalNumberWithString:mantissa locale:@{@"NSDecimalSeparator":@"."}];
 if(unit){NSRange dot=[mantissa rangeOfString:@"."];NSInteger places=dot.location==NSNotFound?0:(NSInteger)(mantissa.length-dot.location-1);NSDecimalNumber *quantum=[NSDecimalNumber decimalNumberWithMantissa:1 exponent:(short)-places isNegative:NO];bound=[bound decimalNumberBySubtracting:quantum];if([bound compare:NSDecimalNumber.zero]==NSOrderedAscending)bound=NSDecimalNumber.zero;bound=[bound decimalNumberByMultiplyingBy:[NSDecimalNumber decimalNumberWithString:unit.stringValue]];}
 return [bound compare:[NSDecimalNumber decimalNumberWithString:[NSString stringWithFormat:@"%llu",threshold]]]!=NSOrderedAscending;
}
static NSMutableURLRequest *TEVideoConfigPublicRequest(NSString *post,NSString *guest){
 BOOL activation=post==nil;if(!activation&&(!TEVideoConfigPostID(post)||![guest isKindOfClass:NSString.class]||!guest.length||guest.length>128))return nil;
 NSString *path=activation?@"guest/activate.json":[NSString stringWithFormat:@"videos/tweet/config/%@.json",post];
 NSMutableURLRequest *request=[NSMutableURLRequest requestWithURL:[NSURL URLWithString:[@"https://api.x.com/1.1/" stringByAppendingString:path]] cachePolicy:NSURLRequestReloadIgnoringLocalCacheData timeoutInterval:15];request.HTTPMethod=activation?@"POST":@"GET";request.HTTPShouldHandleCookies=NO;[request setValue:@"1" forHTTPHeaderField:@"X-TweetEnabler-Internal"];[NSURLProtocol setProperty:@YES forKey:AppliedKey inRequest:request];
 [request setValue:@"Bearer AAAAAAAAAAAAAAAAAAAAANRILgAAAAAAnNwIzUejRCOuH5E6I8xnZz4puTs%3D1Zv7ttfk8LF81IUq16cHjhLTvJu4FA33AGWWjCpTnA" forHTTPHeaderField:@"Authorization"];[request setValue:@"Mozilla/5.0" forHTTPHeaderField:@"User-Agent"];[request setValue:@"en-US" forHTTPHeaderField:@"Accept-Language"];[request setValue:@"gzip, deflate" forHTTPHeaderField:@"Accept-Encoding"];if(!activation)[request setValue:guest forHTTPHeaderField:@"x-guest-token"];return request;
}
