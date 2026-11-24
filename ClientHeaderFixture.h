// Temporary interoperability fixture from the public X client, not an account
// credential. It cannot change the destination/method of an arbitrary request.
static NSString *ExactPublicHeader(NSDictionary *proof,NSString *method,NSString *path,NSTimeInterval now){
 if(![proof isKindOfClass:NSDictionary.class]||![proof[@"method"]isEqual:method]||![proof[@"path"]isEqual:path])return nil;
 NSString *header=proof[@"header"];id timestamp=proof[@"generated_at"];
 if(![header isKindOfClass:NSString.class]||header.length<32||header.length>512||![timestamp isKindOfClass:NSNumber.class])return nil;
 NSTimeInterval age=now-[timestamp doubleValue];if(age< -30||age>300)return nil;
 NSCharacterSet *bad=[[NSCharacterSet characterSetWithCharactersInString:@"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=_-"]invertedSet];
 return [header rangeOfCharacterFromSet:bad].location==NSNotFound?header:nil;
}
static NSString *PublicReadProof(NSDictionary *proof,NSTimeInterval now){return ExactPublicHeader(proof,@"GET",@"/1.1/account/settings.json",now);}
static NSDictionary *ReadPublicFixture(NSString *path){
 NSData *file=[NSData dataWithContentsOfFile:path];id obj=(file.length&&file.length<4096)?[NSJSONSerialization JSONObjectWithData:file options:0 error:NULL]:nil;
 return [obj isKindOfClass:NSDictionary.class]?obj:nil;
}
static NSMutableURLRequest *ProfileAPIRequest(NSURLRequest *source,NSDictionary *proof,NSTimeInterval now){
 if(![source.URL.scheme.lowercaseString isEqual:@"https"]||![source.URL.host.lowercaseString isEqual:@"x.com"]||![source.HTTPMethod isEqual:@"POST"]||![@[@"/i/api/1.1/account/update_profile.json",@"/1.1/account/update_profile.json"]containsObject:source.URL.path])return nil;
 NSString *header=ExactPublicHeader(proof,@"POST",@"/1.1/account/update_profile.json",now);if(!header)return nil;
 NSURLComponents *url=[NSURLComponents componentsWithURL:source.URL resolvingAgainstBaseURL:NO];url.host=@"api.x.com";url.path=@"/1.1/account/update_profile.json";if(!url.URL)return nil;
 NSMutableURLRequest *out=[source mutableCopy];out.URL=url.URL;[out setValue:nil forHTTPHeaderField:@"Host"];[out setValue:header forHTTPHeaderField:@"x-client-transaction-id"];return out;
}
