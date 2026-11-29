#pragma once
// Keychain schema reconstructed from upstream 0x07788 and 0x14120.
// Original author: himais0giiiin (MIT). Only the named service/account is queried.
#import <Foundation/Foundation.h>
#import <Security/Security.h>
#import "WebSessionInput.h"
static NSString *const TEWebSessionService=@"com.himais0giiiin.twenabler.web-session";
static NSDictionary *TEWebSessionDecodeData(NSData *data){
 if(![data isKindOfClass:NSData.class]||data.length>65536)return nil;
 id value=[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL];
 if(![value isKindOfClass:NSDictionary.class]||!TEWebAuthTokenShape(value[@"auth_token"]))return nil;
 id csrf=value[@"ct0"];if(csrf&&![csrf isKindOfClass:NSString.class])return nil;
 NSMutableDictionary *session=[@{@"auth_token":value[@"auth_token"]}mutableCopy];if([csrf length])session[@"ct0"]=csrf;return session;
}
static NSDictionary *TEWebSessionKeychainQuery(NSString *account){
 return @{(__bridge id)kSecClass:(__bridge id)kSecClassGenericPassword,(__bridge id)kSecAttrService:TEWebSessionService,(__bridge id)kSecAttrAccount:account.length?account:@"default"};
}
static NSDictionary *TEWebSessionLoad(NSString *account){
 NSMutableDictionary *query=[TEWebSessionKeychainQuery(account)mutableCopy];query[(__bridge id)kSecReturnData]=@YES;query[(__bridge id)kSecMatchLimit]=(__bridge id)kSecMatchLimitOne;
 CFTypeRef result=NULL;OSStatus status=SecItemCopyMatching((__bridge CFDictionaryRef)query,&result);
 id data=CFBridgingRelease(result);return status==errSecSuccess?TEWebSessionDecodeData(data):nil;
}
static OSStatus TEWebSessionSave(NSString *account,NSDictionary *session){
 NSData *data=[session isKindOfClass:NSDictionary.class]&&[NSJSONSerialization isValidJSONObject:session]?[NSJSONSerialization dataWithJSONObject:session options:0 error:NULL]:nil;
 if(!TEWebSessionDecodeData(data))return errSecParam;
 NSDictionary *query=TEWebSessionKeychainQuery(account),*attributes=@{(__bridge id)kSecValueData:data};
 OSStatus status=SecItemUpdate((__bridge CFDictionaryRef)query,(__bridge CFDictionaryRef)attributes);
 if(status==errSecItemNotFound){NSMutableDictionary *item=[query mutableCopy];[item addEntriesFromDictionary:attributes];item[(__bridge id)kSecAttrAccessible]=(__bridge id)kSecAttrAccessibleAfterFirstUnlockThisDeviceOnly;status=SecItemAdd((__bridge CFDictionaryRef)item,NULL);}
 return status;
}
