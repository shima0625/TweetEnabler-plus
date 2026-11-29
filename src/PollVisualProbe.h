// Capture only the deliberately opened, known public test post's controller.
// The image stays in the app cache and is never included in the source package.
#ifndef TE_TEST_BUILD
static UIViewController *TEPublicPollController(UIViewController *controller,NSUInteger depth){
 if(!controller||depth>16)return nil;Class details=objc_lookUpClass("T1TweetDetailsViewController");SEL selector=sel_registerName("statusID");if(details&&[controller isKindOfClass:details]&&controller.isViewLoaded&&controller.view.window&&[controller respondsToSelector:selector]){Method method=class_getInstanceMethod(controller.class,selector);char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));if(type[0]=='q'&&((long long(*)(id,SEL))objc_msgSend)(controller,selector)==1604617643973124097LL)return controller;}
 UIViewController *found=TEPublicPollController(controller.presentedViewController,depth+1);if(found)return found;for(UIViewController *child in controller.childViewControllers){found=TEPublicPollController(child,depth+1);if(found)return found;}return nil;
}
static BOOL TEHasEditingResponder(UIView *view){if(view.isFirstResponder)return YES;for(UIView *child in view.subviews)if(TEHasEditingResponder(child))return YES;return NO;}
static void TECountPollViews(UIView *view,NSUInteger *cards,NSUInteger *results){if(view.hidden||view.alpha<0.01)return;NSString *name=NSStringFromClass(view.class);if([name isEqual:@"T1PollingCardView"])(*cards)++;if([name isEqual:@"T1PollingResultsView"])(*results)++;for(UIView *child in view.subviews)TECountPollViews(child,cards,results);}
static void TEProbePublicPollUI(void){
 static BOOL scheduled=NO;pthread_mutex_lock(&LogLock);BOOL skip=scheduled;scheduled=YES;pthread_mutex_unlock(&LogLock);if(skip)return;
 dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(1.0*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
  UIApplication *app=UIApplication.sharedApplication;UIWindow *window=app.keyWindow;UIViewController *controller=app.applicationState==UIApplicationStateActive?TEPublicPollController(window.rootViewController,0):nil;
  if(!controller||TEHasEditingResponder(controller.view)){Log(@"poll-ui public_view=0 capture_skipped=1");pthread_mutex_lock(&LogLock);scheduled=NO;pthread_mutex_unlock(&LogLock);return;}
  UIView *view=controller.view;NSUInteger cards=0,results=0;TECountPollViews(view,&cards,&results);UIGraphicsBeginImageContextWithOptions(view.bounds.size,NO,UIScreen.mainScreen.scale);BOOL drawn=[view drawViewHierarchyInRect:view.bounds afterScreenUpdates:NO];UIImage *capture=drawn?UIGraphicsGetImageFromCurrentImageContext():nil;NSData *png=capture?UIImagePNGRepresentation(capture):nil;UIGraphicsEndImageContext();
  NSString *path=[NSSearchPathForDirectoriesInDomains(NSCachesDirectory,NSUserDomainMask,YES).firstObject stringByAppendingPathComponent:@"TEPublicPollView.png"];BOOL saved=png.length&&[png writeToFile:path atomically:YES];if(saved)chmod(path.fileSystemRepresentation,0600);
  Log([NSString stringWithFormat:@"poll-ui public_view=1 cards=%lu results=%lu capture=%d",(unsigned long)cards,(unsigned long)results,saved]);
 });
}
#endif
