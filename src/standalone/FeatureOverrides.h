#pragma once
// Native feature contracts reconstructed from upstream 0x2bfdc / 0x2c350.
// Original author: himais0giiiin (MIT).
#include <dlfcn.h>
static BOOL TEStandaloneProfileFeature(id key){
 if(![key isKindOfClass:NSString.class])return NO;
 static NSString *profileKey;static dispatch_once_t once;dispatch_once(&once,^{NSString * __unsafe_unretained const *symbol=(NSString * __unsafe_unretained const *)dlsym(RTLD_DEFAULT,"T1FeatureSwitchUrtProfileTweetsTimeline7086Key");if(symbol)profileKey=*symbol;});
 return (profileKey.length&&[key isEqual:profileKey])||[key rangeOfString:@"urt_profile_tweets_timeline"].location!=NSNotFound;
}
static BOOL TEStandaloneNotificationFeature(id key){return [key isKindOfClass:NSString.class]&&[@[@"ios_ntab_urt_6720",@"ntab_urt"]containsObject:key];}
static BOOL TEStandaloneFeatureBool(id key,BOOL original){
 if(TEStandaloneNotificationFeature(key))return YES;
 if(TEStandaloneProfileFeature(key)){id value=TEStandalonePreferences()[@"urt_profile"];if([value respondsToSelector:@selector(boolValue)])return [value boolValue];}
 return original;
}
static id TEStandaloneFeatureString(id key,id original){
 if(TEStandaloneNotificationFeature(key))return @"ntab_urt";
 if(TEStandaloneProfileFeature(key)){id value=TEStandalonePreferences()[@"urt_profile"];return [value isKindOfClass:NSString.class]&&[value length]?value:@"enabled";}
 return original;
}
static BOOL (*TEStandaloneBoolKeyOriginal)(id,SEL,id),(*TEStandaloneBoolNameOriginal)(id,SEL,id);
static id (*TEStandaloneStringKeyOriginal)(id,SEL,id),(*TEStandaloneStringNameOriginal)(id,SEL,id);
static BOOL TEStandaloneBoolKey(id owner,SEL selector,id key){return TEStandaloneFeatureBool(key,TEStandaloneBoolKeyOriginal(owner,selector,key));}
static BOOL TEStandaloneBoolName(id owner,SEL selector,id key){return TEStandaloneFeatureBool(key,TEStandaloneBoolNameOriginal(owner,selector,key));}
static id TEStandaloneStringKey(id owner,SEL selector,id key){return TEStandaloneFeatureString(key,TEStandaloneStringKeyOriginal(owner,selector,key));}
static id TEStandaloneStringName(id owner,SEL selector,id key){return TEStandaloneFeatureString(key,TEStandaloneStringNameOriginal(owner,selector,key));}
static void TEStandaloneInstallFeatures(void){
 Class cls=objc_lookUpClass("TFSFeatureSwitches");if(!cls)return;
 for(NSString *name in @[@"boolForKey:",@"boolForName:",@"stringForKey:",@"stringForName:"]){SEL selector=NSSelectorFromString(name);Method method=class_getInstanceMethod(cls,selector);if(!method||method_getNumberOfArguments(method)!=3)continue;char type[8]={0};method_getReturnType(method,type,sizeof(type));
  if([name isEqual:@"boolForKey:"]&&(type[0]=='B'||type[0]=='c'))MSHookMessageEx(cls,selector,(IMP)TEStandaloneBoolKey,(IMP *)&TEStandaloneBoolKeyOriginal);
  else if([name isEqual:@"boolForName:"]&&(type[0]=='B'||type[0]=='c'))MSHookMessageEx(cls,selector,(IMP)TEStandaloneBoolName,(IMP *)&TEStandaloneBoolNameOriginal);
  else if([name isEqual:@"stringForKey:"]&&type[0]=='@')MSHookMessageEx(cls,selector,(IMP)TEStandaloneStringKey,(IMP *)&TEStandaloneStringKeyOriginal);
  else if([name isEqual:@"stringForName:"]&&type[0]=='@')MSHookMessageEx(cls,selector,(IMP)TEStandaloneStringName,(IMP *)&TEStandaloneStringNameOriginal);
 }
}
