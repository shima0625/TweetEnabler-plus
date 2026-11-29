// Observe the original native event client; session identifiers never leave it.
static void (*TEOriginalPipelineEvent)(id,SEL,id);
static void (*TEOriginalPipelineSubscriptionResult)(id,SEL,id,id,id);
static void TEPipelineEvent(id self,SEL command,id event){
 TEOriginalPipelineEvent(self,command,event);SEL configSelector=sel_registerName("config");id config=[event respondsToSelector:configSelector]?((id(*)(id,SEL))objc_msgSend)(event,configSelector):nil;if(config&&[config respondsToSelector:sel_registerName("sessionID")]){id session=((id(*)(id,SEL))objc_msgSend)(config,sel_registerName("sessionID"));Log([NSString stringWithFormat:@"pipeline-native session_established=%d",[session isKindOfClass:NSString.class]&&[session length]>0]);}
}
static NSUInteger TEPipelineTopicCount(id topics){return [topics isKindOfClass:NSArray.class]||[topics isKindOfClass:NSSet.class]||[topics isKindOfClass:NSDictionary.class]?[topics count]:0;}
static void TEPipelineSubscriptionResult(id self,SEL command,id topics,id failed,id error){
 TEOriginalPipelineSubscriptionResult(self,command,topics,failed,error);NSInteger code=[error isKindOfClass:NSError.class]?[error code]:error?-1:0;Log([NSString stringWithFormat:@"pipeline-native subscribed=%lu failed=%lu error=%ld",(unsigned long)TEPipelineTopicCount(topics),(unsigned long)TEPipelineTopicCount(failed),(long)code]);
}
#ifndef TE_TEST_BUILD
static void TEInstallNativePipelineDiagnostics(void){
 Class connection=objc_lookUpClass("TLPEventStreamConnection"),manager=objc_lookUpClass("TLPNetworkManager");SEL event=sel_registerName("handleSystemEvent:"),result=sel_registerName("didReceiveSubscribeResponseForTopics:failedTopics:error:");Method method=connection?class_getInstanceMethod(connection,event):NULL;char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));if(method&&type[0]=='v'&&method_getNumberOfArguments(method)==3)MSHookMessageEx(connection,event,(IMP)TEPipelineEvent,(IMP *)&TEOriginalPipelineEvent);
 method=manager?class_getInstanceMethod(manager,result):NULL;if(method){memset(type,0,sizeof(type));method_getReturnType(method,type,sizeof(type));if(type[0]=='v'&&method_getNumberOfArguments(method)==5)MSHookMessageEx(manager,result,(IMP)TEPipelineSubscriptionResult,(IMP *)&TEOriginalPipelineSubscriptionResult);}
}
#endif
