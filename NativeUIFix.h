// Selector verified in the decrypted Twitter 7.29.1 T1Twitter image:
// -[TFNTwitterAccount isGuideTabsEnabled] at 0x5c740.
// The existing guide container adds its native Trending tab when this is true.
static BOOL NativeGuideTabs(id account,SEL command){return YES;}
#ifndef TE_TEST_BUILD
static void (*TEOriginalProfileSubmit)(id,SEL);
static void NativeProfileSubmit(id controller,SEL command){
 if(TEClientHeaderReady()){TEOriginalProfileSubmit(controller,command);return;}
 TEEnsureHeaderBootstrap();Log(@"native-header profile save waits for public initialization; no request sent");
 if([controller isKindOfClass:UIViewController.class]&&![(UIViewController *)controller presentedViewController]){
  UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"接続準備中" message:@"少し待ってから、もう一度保存してください。入力内容はそのまま残っています。" preferredStyle:UIAlertControllerStyleAlert];
  [alert addAction:[UIAlertAction actionWithTitle:@"OK" style:UIAlertActionStyleDefault handler:nil]];[(UIViewController *)controller presentViewController:alert animated:YES completion:nil];
 }
}
#endif
static void InstallNativeUIFixes(void){
 Class account=objc_lookUpClass("TFNTwitterAccount");SEL selector=sel_registerName("isGuideTabsEnabled");
 Method method=account?class_getInstanceMethod(account,selector):NULL;
 if(method&&method_getNumberOfArguments(method)==2){
  char result[8]={0};method_getReturnType(method,result,sizeof(result));
  if(result[0]=='B'||result[0]=='c'){MSHookMessageEx(account,selector,(IMP)NativeGuideTabs,NULL);Log(@"native-ui guide-tabs hook installed");}
 }
#ifndef TE_TEST_BUILD
 Class profile=objc_lookUpClass("T1EditProfileViewController");SEL submit=sel_registerName("submitForm");Method save=profile?class_getInstanceMethod(profile,submit):NULL;
 if(save&&method_getNumberOfArguments(save)==2){char result[8]={0};method_getReturnType(save,result,sizeof(result));if(result[0]=='v'){MSHookMessageEx(profile,submit,(IMP)NativeProfileSubmit,(IMP *)&TEOriginalProfileSubmit);Log(@"native-ui profile initialization guard installed");}}
#endif
}
