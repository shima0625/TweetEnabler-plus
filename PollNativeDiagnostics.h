// Observe model acceptance and account-level filtering; do not replace results.
static id (*TEOriginalPollBindings)(id,SEL,id,id __autoreleasing *,BOOL);
static id (*TEOriginalCanonicalCard)(id,SEL);
static id (*TEOriginalVisibleCard)(id,SEL,id);
static void TEPollNativeLog(NSString *message){static NSUInteger remaining=40;pthread_mutex_lock(&LogLock);BOOL allowed=remaining>0;if(allowed)remaining--;pthread_mutex_unlock(&LogLock);if(allowed)Log([@"poll-native " stringByAppendingString:message]);}
static BOOL TEPollModel(id card){SEL name=sel_registerName("name");return card&&[card respondsToSelector:name]&&TEIsPollCardName(((id(*)(id,SEL))objc_msgSend)(card,name));}
static id TEPollBindings(id cls,SEL command,id bindings,id __autoreleasing *scribe,BOOL strict){
 id result=TEOriginalPollBindings(cls,command,bindings,scribe,strict);if([bindings isKindOfClass:NSDictionary.class]&&bindings[@"choice1_label"])TEPollNativeLog([NSString stringWithFormat:@"bindings accepted=%d",result!=nil]);return result;
}
static id TEPollCanonicalCard(id self,SEL command){
 id result=TEOriginalCanonicalCard(self,command);if(TEPollModel(result))TEPollNativeLog(@"canonical model=1");else if(!result&&[self respondsToSelector:sel_registerName("cardJSONData")]){
  id data=((id(*)(id,SEL))objc_msgSend)(self,sel_registerName("cardJSONData"));if([data isKindOfClass:NSData.class]&&[data length]&&[data length]<128*1024){NSData *needle=[@"poll" dataUsingEncoding:NSUTF8StringEncoding];if([data rangeOfData:needle options:0 range:NSMakeRange(0,[data length])].location!=NSNotFound){id card=[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL];if([card isKindOfClass:NSDictionary.class]&&TEIsPollCardName(card[@"name"]))TEPollNativeLog(@"canonical model=0 raw_poll=1");}}
 }return result;
}
static id TEPollVisibleCard(id self,SEL command,id account){
 id result=TEOriginalVisibleCard(self,command,account);id canonical=[self respondsToSelector:sel_registerName("canonicalStatus")]?((id(*)(id,SEL))objc_msgSend)(self,sel_registerName("canonicalStatus")):nil;id stored=canonical&&[canonical isKindOfClass:objc_lookUpClass("TFNTwitterCanonicalStatus")]&&TEOriginalCanonicalCard?TEOriginalCanonicalCard(canonical,sel_registerName("cardData")):nil;if(TEPollModel(stored)||TEPollModel(result))TEPollNativeLog([NSString stringWithFormat:@"status stored=%d visible=%d",stored!=nil,result!=nil]);return result;
}
#ifndef TE_TEST_BUILD
static void TEInstallPollNativeDiagnostics(void){
 Class data=objc_lookUpClass("TFNTwitterCardData"),canonical=objc_lookUpClass("TFNTwitterCanonicalStatus"),status=objc_lookUpClass("TFNTwitterStatus");SEL parse=sel_registerName("parseRawBindings:scribeDict:failingIfAnyMalformed:");
 Method method=data?class_getClassMethod(data,parse):NULL;char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));if(method&&type[0]=='@'&&method_getNumberOfArguments(method)==5)MSHookMessageEx(object_getClass(data),parse,(IMP)TEPollBindings,(IMP *)&TEOriginalPollBindings);
 method=canonical?class_getInstanceMethod(canonical,sel_registerName("cardData")):NULL;if(method){memset(type,0,sizeof(type));method_getReturnType(method,type,sizeof(type));if(type[0]=='@'&&method_getNumberOfArguments(method)==2)MSHookMessageEx(canonical,sel_registerName("cardData"),(IMP)TEPollCanonicalCard,(IMP *)&TEOriginalCanonicalCard);}
 method=status?class_getInstanceMethod(status,sel_registerName("cardDataForAccount:")):NULL;if(method){memset(type,0,sizeof(type));method_getReturnType(method,type,sizeof(type));if(type[0]=='@'&&method_getNumberOfArguments(method)==3)MSHookMessageEx(status,sel_registerName("cardDataForAccount:"),(IMP)TEPollVisibleCard,(IMP *)&TEOriginalVisibleCard);}
}
#endif
