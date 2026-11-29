#pragma once
// Login result contract reconstructed from upstream 0x1628c.
// Original author: himais0giiiin (MIT).
#import "LegacyResponse.h"
static NSDictionary *TEStandaloneLoginIdentity(id response){
 NSDictionary *user=TEStandaloneDictionary(TEStandaloneAt(response,@"data.viewer.user_results.result"));
 NSString *ident=user[@"rest_id"],*name=TEStandaloneAt(user,@"core.screen_name")?:TEStandaloneAt(user,@"legacy.screen_name");
 if(!TEStandaloneIdentifier(ident)||![name isKindOfClass:NSString.class]||!name.length)return nil;
 return @{@"user_id":ident,@"screen_name":name,@"oauth_token":[ident stringByAppendingString:@"-TEWEBSESSION"],@"oauth_token_secret":@"TEWEBSESSIONSECRET"};
}
static NSString *TEStandaloneResponseCSRF(NSHTTPURLResponse *response){
 if(![response isKindOfClass:NSHTTPURLResponse.class])return nil;
 for(id key in response.allHeaderFields)if([[key description].lowercaseString isEqual:@"set-cookie"]){NSString *value=TEWebCookieInputValue(response.allHeaderFields[key],@"ct0");if(value.length>=16&&TEStandaloneSafeHeaderValue(value))return value;}
 return nil;
}
