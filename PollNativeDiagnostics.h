// Observe model acceptance and account-level filtering; do not replace results.
static id (*TEOriginalPollBindings)(id,SEL,id,id __autoreleasing *,BOOL);
static id (*TEOriginalCanonicalCard)(id,SEL);
static id (*TEOriginalVisibleCard)(id,SEL,id);
static NSInteger (*TEOriginalPrimaryCardType)(id,SEL);
static BOOL TEPollModel(id card);
static void (*TEOriginalVoteNotification)(id,SEL,id);
static void (*TEOriginalSetPollVote)(id,SEL,NSUInteger);
static void TESetPollVote(id self,SEL cmd,NSUInteger index){NSTimeInterval start=NSProcessInfo.processInfo.systemUptime;Log(@"poll-ui-update event=choice-pressed");TEOriginalSetPollVote(self,cmd,index);Log([NSString stringWithFormat:@"poll-ui-update event=local-choice-finished elapsed_ms=%.0f",(NSProcessInfo.processInfo.systemUptime-start)*1000]);}
static BOOL (*TEOriginalPollModelUpdate)(id,SEL,id);
static void TEPollVoteNotification(id self,SEL cmd,id notification){Log(@"poll-ui-update event=vote-response");TEOriginalVoteNotification(self,cmd,notification);}
static BOOL TEPollModelUpdate(id self,SEL cmd,id card){BOOL changed=TEOriginalPollModelUpdate(self,cmd,card);Log([NSString stringWithFormat:@"poll-ui-update event=model-change changed=%d",changed]);return changed;}
static BOOL (*TEOriginalPollRegistered)(id,SEL,id,NSInteger);
static NSUInteger (*TEOriginalPollVerify)(id,SEL,id);
static BOOL (*TEOriginalHasPoll)(id,SEL,id,NSUInteger,id);
static BOOL TEPollRegistered(id self,SEL command,id name,NSInteger mode){BOOL result=TEOriginalPollRegistered(self,command,name,mode);static NSUInteger left=12;if(TEIsPollCardName(name)&&left){left--;Log([NSString stringWithFormat:@"poll-native registered=%d mode=%ld",result,(long)mode]);}return result;}
static NSUInteger TEPollVerify(id self,SEL command,id source){NSUInteger result=TEOriginalPollVerify(self,command,source);id card=[source respondsToSelector:sel_registerName("cardData")]?((id(*)(id,SEL))objc_msgSend)(source,sel_registerName("cardData")):nil;static NSUInteger left=12;if(TEPollModel(card)&&left){left--;Log([NSString stringWithFormat:@"poll-native consistency=%lu",(unsigned long)result]);}return result;}
static BOOL TEHasPoll(id self,SEL command,id model,NSUInteger options,id account){BOOL result=TEOriginalHasPoll(self,command,model,options,account);id card=[model respondsToSelector:sel_registerName("cardData")]?((id(*)(id,SEL))objc_msgSend)(model,sel_registerName("cardData")):nil;static NSUInteger left=20;if(card&&[card respondsToSelector:sel_registerName("name")]&&left){id name=((id(*)(id,SEL))objc_msgSend)(card,sel_registerName("name"));if(TEIsPollCardName(name)||[@[@"summary",@"summary_large_image"]containsObject:name]){left--;Log([NSString stringWithFormat:@"card-layout has_card=%d inline_option=%d kind=%@",result,(options&2048)!=0,TEIsPollCardName(name)?@"poll":@"link"]);}}return result;}
static NSInteger TEPollPrimaryCardType(id self,SEL command){NSInteger result=TEOriginalPrimaryCardType(self,command);id card=TEOriginalCanonicalCard?TEOriginalCanonicalCard(self,sel_registerName("cardData")):nil;static NSUInteger remaining=12;if(TEPollModel(card)&&remaining){remaining--;NSInteger type=((NSInteger(*)(id,SEL))objc_msgSend)(card,sel_registerName("cardType"));Log([NSString stringWithFormat:@"poll-native primary=%ld mapped=%ld",(long)result,(long)type]);}return result;}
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
 Class choiceModel=objc_lookUpClass("T1PollingCardViewModel");SEL choice=sel_registerName("setVoteIndex:");Method choiceMethod=choiceModel?class_getInstanceMethod(choiceModel,choice):NULL;char choiceType[8]={0};if(choiceMethod)method_getReturnType(choiceMethod,choiceType,sizeof(choiceType));if(choiceMethod&&choiceType[0]=='v'&&method_getNumberOfArguments(choiceMethod)==3)MSHookMessageEx(choiceModel,choice,(IMP)TESetPollVote,(IMP *)&TEOriginalSetPollVote);
 Class pollModel=objc_lookUpClass("T1PollingCardViewModel");SEL vote=sel_registerName("_voteResponseNotification:"),update=sel_registerName("_updateFromNotificationCardData:");Method vm=pollModel?class_getInstanceMethod(pollModel,vote):NULL;char vt[8]={0};if(vm)method_getReturnType(vm,vt,sizeof(vt));if(vm&&vt[0]=='v'&&method_getNumberOfArguments(vm)==3)MSHookMessageEx(pollModel,vote,(IMP)TEPollVoteNotification,(IMP *)&TEOriginalVoteNotification);vm=pollModel?class_getInstanceMethod(pollModel,update):NULL;memset(vt,0,sizeof(vt));if(vm)method_getReturnType(vm,vt,sizeof(vt));if(vm&&(vt[0]=='B'||vt[0]=='c')&&method_getNumberOfArguments(vm)==3)MSHookMessageEx(pollModel,update,(IMP)TEPollModelUpdate,(IMP *)&TEOriginalPollModelUpdate);
 Class registry=objc_lookUpClass("T1CardRegistry"),checker=objc_lookUpClass("T1CardConsistencyChecker"),layout=objc_lookUpClass("T1DefaultStatusViewLayoutDelegate");
 if(registry&&class_getInstanceMethod(registry,sel_registerName("isCardRegisteredForCardName:displayMode:")))MSHookMessageEx(registry,sel_registerName("isCardRegisteredForCardName:displayMode:"),(IMP)TEPollRegistered,(IMP *)&TEOriginalPollRegistered);
 if(checker&&class_getInstanceMethod(checker,sel_registerName("verifyCard:")))MSHookMessageEx(checker,sel_registerName("verifyCard:"),(IMP)TEPollVerify,(IMP *)&TEOriginalPollVerify);
 if(layout&&class_getInstanceMethod(layout,sel_registerName("_t1_hasCardForViewModel:options:account:")))MSHookMessageEx(layout,sel_registerName("_t1_hasCardForViewModel:options:account:"),(IMP)TEHasPoll,(IMP *)&TEOriginalHasPoll);
 Class data=objc_lookUpClass("TFNTwitterCardData"),canonical=objc_lookUpClass("TFNTwitterCanonicalStatus"),status=objc_lookUpClass("TFNTwitterStatus");SEL parse=sel_registerName("parseRawBindings:scribeDict:failingIfAnyMalformed:");
 Method method=data?class_getClassMethod(data,parse):NULL;char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));if(method&&type[0]=='@'&&method_getNumberOfArguments(method)==5)MSHookMessageEx(object_getClass(data),parse,(IMP)TEPollBindings,(IMP *)&TEOriginalPollBindings);
 method=canonical?class_getInstanceMethod(canonical,sel_registerName("cardData")):NULL;if(method){memset(type,0,sizeof(type));method_getReturnType(method,type,sizeof(type));if(type[0]=='@'&&method_getNumberOfArguments(method)==2)MSHookMessageEx(canonical,sel_registerName("cardData"),(IMP)TEPollCanonicalCard,(IMP *)&TEOriginalCanonicalCard);}
 method=status?class_getInstanceMethod(status,sel_registerName("cardDataForAccount:")):NULL;if(method){memset(type,0,sizeof(type));method_getReturnType(method,type,sizeof(type));if(type[0]=='@'&&method_getNumberOfArguments(method)==3)MSHookMessageEx(status,sel_registerName("cardDataForAccount:"),(IMP)TEPollVisibleCard,(IMP *)&TEOriginalVisibleCard);}
 method=canonical?class_getInstanceMethod(canonical,sel_registerName("primaryCardType")):NULL;if(method){memset(type,0,sizeof(type));method_getReturnType(method,type,sizeof(type));if((type[0]=='q'||type[0]=='i')&&method_getNumberOfArguments(method)==2)MSHookMessageEx(canonical,sel_registerName("primaryCardType"),(IMP)TEPollPrimaryCardType,(IMP *)&TEOriginalPrimaryCardType);}
}
#endif
