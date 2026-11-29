// Avoid repeated native cache lookups for an already fulfilled autoplay request.
// All pauses and all changed/missing player contexts still call the original.
#ifndef TE_TEST_BUILD
#include <mach/mach_time.h>
@interface TEShimaAutoplayState:NSObject
@property BOOL valid;
@property uintptr_t player,identity;
@property double checkedAt;
@property NSUInteger epoch;
@end
@implementation TEShimaAutoplayState @end
static char TEAutoplayStateKey;
static NSUInteger TEAutoplayEpoch,TEAutoplayCoalesced;
#ifdef TE_SCROLL_FRAME_PROBE
static BOOL TEAutoplayCompatEnabled=YES;
#endif
static double TEAutoplayClock(void){static double scale;static dispatch_once_t once;dispatch_once(&once,^{mach_timebase_info_data_t info;mach_timebase_info(&info);scale=(double)info.numer/info.denom/1e9;});return mach_absolute_time()*scale;}
#ifndef TE_AUTOPLAY_CLOCK
#define TE_AUTOPLAY_CLOCK TEAutoplayClock
#endif
static BOOL TEAutoplayFulfilled(id view,id *playerOut,id *identityOut){
 if(![view isKindOfClass:UIView.class]||![(UIView *)view window]||!TEVideoBoolGetter(view,@"shouldAutoplay"))return NO;
 id playerView=TEVideoObjectGetter(view,@"tavPlayerView"),player=TEVideoObjectGetter(playerView,@"player"),identity=TEVideoObjectGetter(view,@"viewModelPlayerFactoryIdentifiable");
 if(![playerView isKindOfClass:UIView.class]||![(UIView *)playerView superview]||!player||!identity||!TEVideoBoolGetter(player,@"playbackRequested"))return NO;
 id playback=TEVideoObjectGetter(player,@"playbackState");if(!playback||TEVideoBoolGetter(playback,@"didPlayToEndTime"))return NO;
 if(playerOut)*playerOut=player;if(identityOut)*identityOut=identity;return YES;
}
static void (*TEOrigAutoplaySet)(id,SEL,BOOL);
static void TEAutoplaySet(id self,SEL cmd,BOOL desired){
 TEShimaAutoplayState *state=objc_getAssociatedObject(self,&TEAutoplayStateKey);
#ifdef TE_SCROLL_FRAME_PROBE
 if(!TEAutoplayCompatEnabled){state.valid=NO;TEOrigAutoplaySet(self,cmd,desired);return;}
#endif
 if(!desired||!NSThread.isMainThread){state.valid=NO;TEOrigAutoplaySet(self,cmd,desired);return;}
 double now=TE_AUTOPLAY_CLOCK();id player=nil,identity=nil;
 if(state.valid&&state.epoch==TEAutoplayEpoch&&now>=state.checkedAt&&now-state.checkedAt<0.05&&TEAutoplayFulfilled(self,&player,&identity)&&state.player==(uintptr_t)(__bridge void *)player&&state.identity==(uintptr_t)(__bridge void *)identity){TEAutoplayCoalesced++;return;}
 if(state)state.valid=NO;TEOrigAutoplaySet(self,cmd,desired);
 if(TEAutoplayFulfilled(self,&player,&identity)){
  if(!state){state=[TEShimaAutoplayState new];objc_setAssociatedObject(self,&TEAutoplayStateKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);}
  state.player=(uintptr_t)(__bridge void *)player;state.identity=(uintptr_t)(__bridge void *)identity;state.checkedAt=TE_AUTOPLAY_CLOCK();state.epoch=TEAutoplayEpoch;state.valid=YES;
 }
}
static void (*TEOrigAutoplayModel)(id,SEL,id,BOOL);
static void TEAutoplayModel(id self,SEL cmd,id model,BOOL enabled){TEShimaAutoplayState *state=objc_getAssociatedObject(self,&TEAutoplayStateKey);state.valid=NO;TEOrigAutoplayModel(self,cmd,model,enabled);}
static void TEInstallAutoplayCompat(void){
 Class cls=objc_lookUpClass("T1InlineMediaView");struct{const char *name;unsigned args;IMP replacement;IMP *original;}hooks[]={
 {"setShouldAutoplay:",3,(IMP)TEAutoplaySet,(IMP *)&TEOrigAutoplaySet},
 {"updateWithViewModel:viewCountsEnabled:",4,(IMP)TEAutoplayModel,(IMP *)&TEOrigAutoplayModel}};
 for(unsigned i=0;i<2;i++){SEL selector=sel_registerName(hooks[i].name);Method method=cls?class_getInstanceMethod(cls,selector):NULL;char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));if(!method||method_getNumberOfArguments(method)!=hooks[i].args||type[0]!='v')return;}
 for(unsigned i=0;i<2;i++)MSHookMessageEx(cls,sel_registerName(hooks[i].name),hooks[i].replacement,hooks[i].original);
 [[NSNotificationCenter defaultCenter]addObserverForName:UIApplicationDidReceiveMemoryWarningNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(NSNotification *note){TEAutoplayEpoch++;}];
 Log(@"native-ui bounded fulfilled-autoplay coalescing installed");
}
#endif
