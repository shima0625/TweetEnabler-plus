// Memoize the native pure string/font measurement used by author/timestamp layout.
// Text, fonts, line breaking and rounding remain entirely in the original method.
#ifndef TE_TEST_BUILD
#import <CoreText/CoreText.h>
#include <math.h>
static NSCache *TETextMeasureCache;
static pthread_mutex_t TETextMeasureLock=PTHREAD_MUTEX_INITIALIZER;
static NSUInteger TETextMeasureEpoch;
static CGSize (*TEOrigTextMeasure)(id,SEL,id);
#ifdef TE_SCROLL_FRAME_PROBE
static BOOL TETextMeasureTimingActive,TETextMeasureCompatEnabled=YES;
static NSUInteger TETextMeasureHits,TETextMeasureMisses;
static double TETextMeasureNativeTotal,TETextMeasureNativeWorst;
#endif
static void TETextMeasureInvalidate(void){pthread_mutex_lock(&TETextMeasureLock);TETextMeasureEpoch++;[TETextMeasureCache removeAllObjects];pthread_mutex_unlock(&TETextMeasureLock);}
static void TETextMeasureFontChange(CFNotificationCenterRef center,void *observer,CFStringRef name,const void *object,CFDictionaryRef info){TETextMeasureInvalidate();}
static CGSize TETextMeasure(id string,SEL command,id font){
#ifdef TE_SCROLL_FRAME_PROBE
 if(!TETextMeasureCompatEnabled)return TEOrigTextMeasure(string,command,font);
#endif
 if(![string isKindOfClass:NSString.class]||[string length]>256||![font isKindOfClass:UIFont.class])return TEOrigTextMeasure(string,command,font);
 pthread_mutex_lock(&TETextMeasureLock);NSUInteger epoch=TETextMeasureEpoch;pthread_mutex_unlock(&TETextMeasureLock);
 NSArray *key=@[[string copy],font,@(epoch)];NSValue *value=[TETextMeasureCache objectForKey:key];
 if(value){CGSize size;[value getValue:&size];
#ifdef TE_SCROLL_FRAME_PROBE
  if(TETextMeasureTimingActive&&NSThread.isMainThread)TETextMeasureHits++;
#endif
  return size;
 }
#ifdef TE_SCROLL_FRAME_PROBE
 BOOL timing=TETextMeasureTimingActive&&NSThread.isMainThread;double began=timing?CFAbsoluteTimeGetCurrent():0;
#endif
 CGSize size=TEOrigTextMeasure(string,command,font);
#ifdef TE_SCROLL_FRAME_PROBE
 if(timing){double elapsed=CFAbsoluteTimeGetCurrent()-began;TETextMeasureMisses++;TETextMeasureNativeTotal+=elapsed;TETextMeasureNativeWorst=MAX(TETextMeasureNativeWorst,elapsed);}
#endif
 if(isfinite(size.width)&&isfinite(size.height)&&size.width>=0&&size.height>=0){pthread_mutex_lock(&TETextMeasureLock);if(epoch==TETextMeasureEpoch)[TETextMeasureCache setObject:[NSValue valueWithBytes:&size objCType:@encode(CGSize)] forKey:key cost:[string length]*sizeof(unichar)+128];pthread_mutex_unlock(&TETextMeasureLock);}
 return size;
}
static void TEInstallTextMeasureCompat(void){
 Class cls=NSString.class;SEL selector=sel_registerName("tfn_sizeWithFont:");Method method=class_getInstanceMethod(cls,selector);char result[128]={0};if(method)method_getReturnType(method,result,sizeof(result));if(!method||method_getNumberOfArguments(method)!=3||!strstr(result,"CGSize"))return;
 NSUInteger size=0;NSGetSizeAndAlignment(result,&size,NULL);if(size!=sizeof(CGSize))return;
 TETextMeasureCache=[NSCache new];TETextMeasureCache.countLimit=256;TETextMeasureCache.totalCostLimit=256*1024;
 MSHookMessageEx(cls,selector,(IMP)TETextMeasure,(IMP *)&TEOrigTextMeasure);
 for(NSString *name in @[UIApplicationDidReceiveMemoryWarningNotification,UIContentSizeCategoryDidChangeNotification,NSCurrentLocaleDidChangeNotification])[[NSNotificationCenter defaultCenter]addObserverForName:name object:nil queue:nil usingBlock:^(NSNotification *note){TETextMeasureInvalidate();}];
 CFNotificationCenterAddObserver(CFNotificationCenterGetLocalCenter(),NULL,TETextMeasureFontChange,kCTFontManagerRegisteredFontsChangedNotification,NULL,CFNotificationSuspensionBehaviorDeliverImmediately);
 Log(@"native-ui native string/font measurement cache installed");
}
#endif
