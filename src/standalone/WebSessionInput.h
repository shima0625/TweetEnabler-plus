#pragma once
// Reconstructed from TweetEnabler 0.3.7 ARM64 functions 0x16d3c,
// 0x2b4d0 and 0x2b900. Original author: himais0giiiin (MIT).
// Pure parsing only: no credential storage, logging or network access.
#import <Foundation/Foundation.h>
static NSString *TEWebCookieInputValue(NSString *input,NSString *name){
 if(![input isKindOfClass:NSString.class]||!name.length)return nil;
 NSString *prefix=[name stringByAppendingString:@"="];
 for(NSString *piece in [input componentsSeparatedByCharactersInSet:[NSCharacterSet characterSetWithCharactersInString:@";,"]]){
  NSString *part=[piece stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
  if([part hasPrefix:prefix]){NSString *value=[[part substringFromIndex:prefix.length]stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];value=[value stringByTrimmingCharactersInSet:[NSCharacterSet characterSetWithCharactersInString:@"\"'"]];value=[value stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];if(value.length)return value;}
 }
 return nil;
}
static BOOL TEWebAuthTokenShape(id input){
 if(![input isKindOfClass:NSString.class])return NO;
 NSString *token=input;
 return token.length>=32&&token.length<=64&&[token rangeOfCharacterFromSet:[NSCharacterSet characterSetWithCharactersInString:@"0123456789abcdefABCDEF"].invertedSet].location==NSNotFound;
}
static NSDictionary *TEWebSessionInput(id input){
 if(![input isKindOfClass:NSString.class])return nil;
 NSString *text=[input stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
 NSString *token=TEWebCookieInputValue(text,@"auth_token"),*csrf=nil;
 if(TEWebAuthTokenShape(token))csrf=TEWebCookieInputValue(text,@"ct0");
 else {if(!TEWebAuthTokenShape(text))return nil;token=text;}
 NSMutableDictionary *result=[@{@"auth_token":token}mutableCopy];if(csrf.length)result[@"ct0"]=csrf;return result;
}
