#ifndef TE_TEST_BUILD
static pthread_mutex_t TEVideoConfigLock=PTHREAD_MUTEX_INITIALIZER;
static NSMutableDictionary *TEVideoConfigRecords;
static NSUInteger TEVideoConfigPending;
static NSHashTable *TEVideoConfigViews;
static char TEVideoPosterAssociation;
static char TEVideoPlayerPosterAssociation;
static void TEVideoRefreshVisible(void);
static void TEVideoQueueVisibleRefresh(void){static BOOL queued;if(!NSThread.isMainThread){dispatch_async(dispatch_get_main_queue(),^{TEVideoQueueVisibleRefresh();});return;}if(queued)return;queued=YES;dispatch_async(dispatch_get_main_queue(),^{queued=NO;TEVideoRefreshVisible();});}
static dispatch_queue_t TEVideoConfigWorker(void){static dispatch_queue_t queue;static dispatch_once_t once;dispatch_once(&once,^{queue=dispatch_queue_create("org.tweetenabler.compatibility.public-video",DISPATCH_QUEUE_SERIAL);});return queue;}
static id TEVideoObjectGetter(id object,NSString *name){SEL selector=NSSelectorFromString(name);Method method=object?class_getInstanceMethod([object class],selector):NULL;char type[8]={0};if(method&&method_getNumberOfArguments(method)==2){method_getReturnType(method,type,sizeof(type));if(type[0]=='@')return ((id(*)(id,SEL))objc_msgSend)(object,selector);}return nil;}
static BOOL TEVideoBoolGetter(id object,NSString *name){SEL selector=NSSelectorFromString(name);Method method=object?class_getInstanceMethod([object class],selector):NULL;char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));return method&&method_getNumberOfArguments(method)==2&&(type[0]=='B'||type[0]=='c')?((BOOL(*)(id,SEL))objc_msgSend)(object,selector):NO;}
static UIView *TEVideoCounterRoot(id object){id root=[object isKindOfClass:UIView.class]?object:TEVideoObjectGetter(object,@"view");return [root isKindOfClass:UIView.class]?root:nil;}
static void TEVideoAssociatePlayer(id player,NSString *poster){if(player&&poster&&![objc_getAssociatedObject(player,&TEVideoPlayerPosterAssociation)isEqual:poster]){objc_setAssociatedObject(player,&TEVideoPlayerPosterAssociation,poster,OBJC_ASSOCIATION_RETAIN_NONATOMIC);TEVideoQueueVisibleRefresh();}}
static void TEVideoMarkPlayerView(id view,NSString *poster,BOOL existingPlayer){if(!view)return;objc_setAssociatedObject(view,&TEVideoPlayerPosterAssociation,poster,OBJC_ASSOCIATION_RETAIN_NONATOMIC);if(existingPlayer)TEVideoAssociatePlayer(TEVideoObjectGetter(view,@"player"),poster);}
static NSString *TEVideoIDGetter(id object,NSString *name){SEL selector=NSSelectorFromString(name);Method method=object?class_getInstanceMethod([object class],selector):NULL;char type[8]={0};if(!method||method_getNumberOfArguments(method)!=2)return nil;method_getReturnType(method,type,sizeof(type));id value=nil;if(type[0]=='q'||type[0]=='Q'){long long ident=((long long(*)(id,SEL))objc_msgSend)(object,selector);if(ident>0)value=[NSString stringWithFormat:@"%lld",ident];}else if(type[0]=='@'){value=((id(*)(id,SEL))objc_msgSend)(object,selector);if([value isKindOfClass:NSNumber.class])value=[value stringValue];}return TEVideoConfigPostID(value)?value:nil;}
static id TEVideoMediaFromModel(id model,NSUInteger depth){
 if(!model||depth>3)return nil;Class media=objc_lookUpClass("TFSTwitterEntityMedia");if(media&&[model isKindOfClass:media])return model;
 for(NSString *key in @[@"primaryMediaInfo",@"mediaEntity",@"entityMedia",@"playerStatus",@"mediaInfo",@"mediaComponent"]){id child=TEVideoObjectGetter(model,key);if(child&&child!=model){id found=TEVideoMediaFromModel(child,depth+1);if(found)return found;}}return nil;
}
static NSString *TEVideoMediaPoster(id media){if(!media)return nil;id cached=objc_getAssociatedObject(media,&TEVideoPosterAssociation);if(cached)return cached==NSNull.null?nil:cached;NSString *poster=TEVideoConfigPosterKey(TEVideoObjectGetter(media,@"mediaURL"));objc_setAssociatedObject(media,&TEVideoPosterAssociation,poster?:NSNull.null,OBJC_ASSOCIATION_RETAIN_NONATOMIC);return poster;}
static NSString *TEVideoBindModel(id model){
 id media=TEVideoMediaFromModel(model,0);NSString *poster=TEVideoMediaPoster(media);NSString *post=TEVideoIDGetter(media,@"sourceStatusID")?:TEVideoIDGetter(model,@"playerStatusID")?:TEVideoIDGetter(model,@"statusID");
 if(poster&&post){pthread_mutex_lock(&TEVideoConfigLock);if(!TEVideoConfigRecords)TEVideoConfigRecords=[NSMutableDictionary dictionary];NSDictionary *old=TEVideoConfigRecords[poster];if(!old||![old[@"post"]isEqual:post]){if(TEVideoConfigRecords.count>=256){NSString *oldest=nil;double at=DBL_MAX;for(NSString *key in TEVideoConfigRecords){double created=[TEVideoConfigRecords[key][@"at"]doubleValue];if(created<at&&! [TEVideoConfigRecords[key][@"pending"]boolValue]){oldest=key;at=created;}}if(oldest)[TEVideoConfigRecords removeObjectForKey:oldest];}if(TEVideoConfigRecords.count<256||old)TEVideoConfigRecords[poster]=@{@"post":post,@"at":@(NSDate.date.timeIntervalSince1970)};}pthread_mutex_unlock(&TEVideoConfigLock);}return poster;
}
#import "VideoConfigNetwork.h"
static NSString *TEVideoConfigLocalized(NSString *display){Class localized=objc_lookUpClass("TFSLocalized");SEL selector=sel_registerName("localizedString:");NSString *plural=nil,*singular=nil;if([localized respondsToSelector:selector]){plural=((id(*)(id,SEL,id))objc_msgSend)(localized,selector,@"VIDEO_VIEW_COUNT_PLURAL_FORMAT");if([display isEqual:@"1"])singular=((id(*)(id,SEL,id))objc_msgSend)(localized,selector,@"VIDEO_VIEW_COUNT_SINGULAR");}return TEVideoConfigLocalizedText(display,plural,singular);}
static void TEVideoRefreshVisible(void);
static NSString *TEVideoConfigDisplay(NSString *poster,BOOL schedule){
 if(!poster)return nil;double now=NSDate.date.timeIntervalSince1970;pthread_mutex_lock(&TEVideoConfigLock);NSDictionary *record=TEVideoConfigRecords[poster];NSString *display=now-[record[@"fetched"]doubleValue]<900?record[@"display"]:nil;NSString *post=record[@"post"];
 BOOL run=schedule&&post&&!display&&![record[@"pending"]boolValue]&&now-[record[@"attempt"]doubleValue]>120&&TEVideoConfigPending<16;
 if(run){NSMutableDictionary *next=[record mutableCopy];next[@"pending"]=@YES;next[@"attempt"]=@(now);TEVideoConfigRecords[poster]=next;TEVideoConfigPending++;}pthread_mutex_unlock(&TEVideoConfigLock);
 if(run)dispatch_async(TEVideoConfigWorker(),^{@autoreleasepool{
  static NSString *guest;static double guestAt,pauseUntil;NSInteger status=0;NSString *value=nil;
  if(NSDate.date.timeIntervalSince1970>=pauseUntil){if(!guest||NSDate.date.timeIntervalSince1970-guestAt>900){id activation=TEVideoPublicJSON(TEVideoConfigPublicRequest(nil,nil),&status);id token=[activation isKindOfClass:NSDictionary.class]?activation[@"guest_token"]:nil;guest=[token isKindOfClass:NSString.class]&&[token length]<128?token:nil;guestAt=NSDate.date.timeIntervalSince1970;}
   if(guest){id result=TEVideoPublicJSON(TEVideoConfigPublicRequest(post,guest),&status);if(status==200)value=TEVideoConfigCount(result,post,[@"https://" stringByAppendingString:poster]);if(status==401)guest=nil;}
  }
  if(status==429)pauseUntil=NSDate.date.timeIntervalSince1970+120;
  pthread_mutex_lock(&TEVideoConfigLock);NSDictionary *current=TEVideoConfigRecords[poster];if([current[@"post"]isEqual:post]){NSMutableDictionary *next=[current mutableCopy];next[@"pending"]=@NO;if(value){next[@"display"]=value;next[@"fetched"]=@(NSDate.date.timeIntervalSince1970);}TEVideoConfigRecords[poster]=next;}TEVideoConfigPending--;pthread_mutex_unlock(&TEVideoConfigLock);
  Log([NSString stringWithFormat:@"video-config status=%ld matched_display=%d",(long)status,value!=nil]);if(value)dispatch_async(dispatch_get_main_queue(),^{TEVideoRefreshVisible();});
 }});
 return display;
}
static NSNumber *TEVideoUnsignedGetter(id object,NSString *name){SEL selector=NSSelectorFromString(name);Method method=object?class_getInstanceMethod([object class],selector):NULL;char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));return method&&method_getNumberOfArguments(method)==2&&(type[0]=='Q'||type[0]=='q')?@(((unsigned long long(*)(id,SEL))objc_msgSend)(object,selector)):nil;}
static BOOL TEVideoConfigVideoPoster(NSString *poster){return [poster hasPrefix:@"pbs.twimg.com/ext_tw_video_thumb/"]||[poster hasPrefix:@"pbs.twimg.com/amplify_video_thumb/"];}
static BOOL (*TEOrigVideoEligibility)(id,SEL,id);
static BOOL TEVideoEligibility(id self,SEL cmd,id status){if(TEOrigVideoEligibility(self,cmd,status))return YES;id media=TEVideoMediaFromModel(status,0);NSNumber *native=TEVideoUnsignedGetter(media,@"videoViewCount");NSString *poster=TEVideoMediaPoster(media);if(!native||native.unsignedLongLongValue||!TEVideoConfigVideoPoster(poster))return NO;Ivar accountIvar=class_getInstanceVariable([self class],"_account");id account=accountIvar&&ivar_getTypeEncoding(accountIvar)[0]=='@'?object_getIvar(self,accountIvar):nil;NSNumber *threshold=TEVideoUnsignedGetter(account,@"displayVideoViewCountThreshold");return threshold&&TEVideoConfigMeetsThreshold(TEVideoConfigDisplay(poster,NO),threshold.unsignedLongLongValue);}
static char TEVideoCellPosterKey;
static NSString *(*TEOrigVideoDetailsString)(id,SEL,unsigned long long);
static NSString *TEVideoDetailsString(id self,SEL cmd,unsigned long long count){if(count>0)return TEOrigVideoDetailsString(self,cmd,count);id media=TEVideoObjectGetter(self,@"mediaEntity");NSString *poster=TEVideoMediaPoster(media);NSString *display=TEVideoConfigDisplay(poster,YES);if(poster&&TEVideoConfigViews&&NSThread.isMainThread)[TEVideoConfigViews addObject:self];if(display)return TEVideoConfigLocalized(display);return count==0&&poster?nil:TEOrigVideoDetailsString(self,cmd,count);}
static void (*TEOrigVideoCellDetails)(id,SEL);
static void TEVideoCellDetails(id self,SEL cmd){NSString *poster=TEVideoBindModel(TEVideoObjectGetter(self,@"status"));objc_setAssociatedObject(self,&TEVideoCellPosterKey,poster,OBJC_ASSOCIATION_RETAIN_NONATOMIC);if(poster&&TEVideoConfigViews&&NSThread.isMainThread)[TEVideoConfigViews addObject:self];if(TEVideoConfigVideoPoster(poster))TEVideoConfigDisplay(poster,YES);TEOrigVideoCellDetails(self,cmd);}
static void (*TEOrigInlineVideoUpdate)(id,SEL,id,BOOL);
static char TEInlineVideoPosterKey,TEInlineVideoEnabledKey;
static void TEInlineVideoUpdate(id self,SEL cmd,id model,BOOL enabled){NSString *previous=objc_getAssociatedObject(self,&TEInlineVideoPosterKey);id oldView=TEVideoObjectGetter(self,@"tavPlayerView"),oldPlayer=TEVideoObjectGetter(oldView,@"player");NSString *poster=TEVideoBindModel(model);objc_setAssociatedObject(self,&TEInlineVideoPosterKey,poster,OBJC_ASSOCIATION_RETAIN_NONATOMIC);objc_setAssociatedObject(self,&TEInlineVideoEnabledKey,@(enabled),OBJC_ASSOCIATION_RETAIN_NONATOMIC);if(poster&&TEVideoConfigViews&&NSThread.isMainThread)[TEVideoConfigViews addObject:self];TEVideoMarkPlayerView(oldView,poster,NO);if(enabled||TEVideoConfigVideoPoster(poster))TEVideoConfigDisplay(poster,YES);TEOrigInlineVideoUpdate(self,cmd,model,enabled);id view=TEVideoObjectGetter(self,@"tavPlayerView"),player=TEVideoObjectGetter(view,@"player");TEVideoMarkPlayerView(view,poster,[previous isEqual:poster]||oldPlayer!=player);}
static void (*TEOrigInlinePlayerView)(id,SEL,id);
static void TEInlinePlayerView(id self,SEL cmd,id view){NSString *poster=objc_getAssociatedObject(self,&TEInlineVideoPosterKey);TEVideoMarkPlayerView(view,poster,NO);TEOrigInlinePlayerView(self,cmd,view);TEVideoMarkPlayerView(view,poster,YES);}
static void (*TEOrigPlayerViewPlayer)(id,SEL,id);
static void TEPlayerViewPlayer(id self,SEL cmd,id player){TEVideoAssociatePlayer(player,objc_getAssociatedObject(self,&TEVideoPlayerPosterAssociation));TEOrigPlayerViewPlayer(self,cmd,player);}
static void (*TEOrigInlinePlayerState)(id,SEL,id,id);
static void TEInlinePlayerState(id self,SEL cmd,id player,id state){TEOrigInlinePlayerState(self,cmd,player,state);if(TEVideoObjectGetter(TEVideoObjectGetter(self,@"tavPlayerView"),@"player")==player)TEVideoAssociatePlayer(player,objc_getAssociatedObject(self,&TEInlineVideoPosterKey));}
static NSString *TEVideoControlPoster(id bar){return objc_getAssociatedObject(TEVideoObjectGetter(bar,@"tavPlayer"),&TEVideoPlayerPosterAssociation);}
static void TEVideoApplyControlBar(id bar){if(!NSThread.isMainThread){TEVideoQueueVisibleRefresh();return;}UIView *root=TEVideoCounterRoot(bar);if(!root.window||root.hidden)return;id count=TEVideoObjectGetter(bar,@"viewCount");if(![count isKindOfClass:NSNumber.class]||[count unsignedLongLongValue])return;id context=TEVideoObjectGetter(TEVideoObjectGetter(TEVideoObjectGetter(bar,@"lastPlaybackState"),@"playlistItem"),@"context");if(TEVideoBoolGetter(context,@"isAd"))return;id label=TEVideoObjectGetter(bar,@"viewCountLabel");if(![label isKindOfClass:UILabel.class])return;NSString *display=TEVideoConfigDisplay(TEVideoControlPoster(bar),YES);if(display){NSString *text=TEVideoConfigLocalized(display);if(![[(UILabel *)label text]isEqual:text])[(UILabel *)label setText:text];if([(UILabel *)label isHidden])[(UILabel *)label setHidden:NO];}else [(UILabel *)label setHidden:YES];}
static void (*TEOrigControlPlayer)(id,SEL,id);
static void TEControlPlayer(id self,SEL cmd,id player){TEOrigControlPlayer(self,cmd,player);if(player&&TEVideoConfigViews&&NSThread.isMainThread)[TEVideoConfigViews addObject:self];TEVideoApplyControlBar(self);}
static void (*TEOrigControlCount)(id,SEL,id);
static void TEControlCount(id self,SEL cmd,id count){TEOrigControlCount(self,cmd,count);if(count&&TEVideoConfigViews&&NSThread.isMainThread)[TEVideoConfigViews addObject:self];TEVideoApplyControlBar(self);}
static void (*TEOrigControlState)(id,SEL,id);
static void TEControlState(id self,SEL cmd,id state){TEOrigControlState(self,cmd,state);if(state&&TEVideoConfigViews&&NSThread.isMainThread)[TEVideoConfigViews addObject:self];TEVideoApplyControlBar(self);}
static void (*TEOrigVideoPillCount)(id,SEL,long long,BOOL);
static void TEVideoPillCount(id self,SEL cmd,long long count,BOOL primary){
 if(count>0){TEOrigVideoPillCount(self,cmd,count,primary);return;}
 UIView *parent=[self isKindOfClass:UIView.class]?[(UIView *)self superview]:nil;
 for(NSUInteger depth=0;parent&&depth<6;depth++,parent=parent.superview){NSString *poster=objc_getAssociatedObject(parent,&TEInlineVideoPosterKey);if(!poster)continue;
  // Native 7.29.1 suppresses this counter below 150 points of frame width.
  if(![objc_getAssociatedObject(parent,&TEInlineVideoEnabledKey)boolValue]||parent.frame.size.width<150||count<0)break;
  NSString *display=TEVideoConfigDisplay(poster,YES);SEL set=sel_registerName(primary?"setText:":"setSecondaryText:");
  if(display&&[self respondsToSelector:set]){NSString *text=TEVideoConfigLocalized(display);id existing=TEVideoObjectGetter(self,primary?@"text":@"secondaryText");if(![existing isEqual:text])((void(*)(id,SEL,id))objc_msgSend)(self,set,text);return;}break;
 }
 TEOrigVideoPillCount(self,cmd,count,primary);
}
static void TEVideoRefreshVisible(void){
 for(id view in TEVideoConfigViews.allObjects){UIView *root=TEVideoCounterRoot(view);if(!root.window||root.hidden)continue;if(![view isKindOfClass:UIView.class]){TEVideoApplyControlBar(view);continue;}NSString *cellPoster=objc_getAssociatedObject(view,&TEVideoCellPosterKey);if(cellPoster){if(TEVideoConfigDisplay(cellPoster,NO)){TEVideoCellDetails(view,sel_registerName("_t1_updateDetailsView"));[root setNeedsLayout];}continue;}NSString *poster=objc_getAssociatedObject(view,&TEInlineVideoPosterKey);
  if(poster){SEL update=sel_registerName("t1_updateViewCountVisibility");if([view respondsToSelector:update])((void(*)(id,SEL))objc_msgSend)(view,update);}
  else{id media=TEVideoObjectGetter(view,@"mediaEntity");NSString *display=TEVideoConfigDisplay(TEVideoMediaPoster(media),NO);if(!display)continue;
   SEL set=sel_registerName("_t1_setPrefixString:displayName:username:isVerified:");Method method=class_getInstanceMethod([view class],set);char result[8]={0};if(method)method_getReturnType(method,result,sizeof(result));
   if(method&&method_getNumberOfArguments(method)==6&&result[0]=='v'){
    id reference=TEVideoObjectGetter(TEVideoObjectGetter(media,@"sourceUser"),@"userReference");id name=TEVideoObjectGetter(reference,@"displayFullName"),username=TEVideoObjectGetter(reference,@"displayUsername");BOOL verified=NO;SEL flag=sel_registerName("isVerified");Method getter=reference?class_getInstanceMethod([reference class],flag):NULL;char type[8]={0};if(getter)method_getReturnType(getter,type,sizeof(type));if(getter&&method_getNumberOfArguments(getter)==2&&(type[0]=='B'||type[0]=='c'))verified=((BOOL(*)(id,SEL))objc_msgSend)(reference,flag);
    ((void(*)(id,SEL,id,id,id,BOOL))objc_msgSend)(view,set,TEVideoConfigLocalized(display),name,username,verified);
   }else{id label=TEVideoObjectGetter(view,@"viewCountLabel");if([label isKindOfClass:UILabel.class]){[(UILabel *)label setText:TEVideoConfigLocalized(display)];[(UILabel *)label setHidden:NO];}}
   [(UIView *)view setNeedsLayout];
  }
 }
}
#ifdef TE_SCROLL_FRAME_PROBE
static BOOL TEVideoViewContainsText(UIView *view,NSString *text,NSUInteger depth){if(depth>20||view.hidden||view.alpha<0.01)return NO;if([view isKindOfClass:UILabel.class]&&[[(UILabel *)view text]isEqual:text]&&view.window&&!CGRectIsEmpty(view.bounds)){UIWindow *window=view.window;CGRect visible=CGRectIntersection([view convertRect:view.bounds toView:window],window.bounds);for(UIView *parent=view.superview;parent;parent=parent.superview){if(parent.hidden||parent.alpha<0.01)return NO;if(parent.clipsToBounds)visible=CGRectIntersection(visible,[parent convertRect:parent.bounds toView:window]);}if(!CGRectIsNull(visible)&&!CGRectIsEmpty(visible))return YES;}for(UIView *child in view.subviews)if(TEVideoViewContainsText(child,text,depth+1))return YES;return NO;}
static void TEVideoVerifyVisible(void){Log([NSString stringWithFormat:@"video-config registered=%lu",(unsigned long)TEVideoConfigViews.allObjects.count]);for(id object in TEVideoConfigViews.allObjects){UIView *root=TEVideoCounterRoot(object);id count=TEVideoObjectGetter(object,@"viewCount");Log([NSString stringWithFormat:@"video-config object=%@ root=%@ window=%d hidden=%d player_bound=%d native_count_present=%d native_count_positive=%d",NSStringFromClass([object class]),NSStringFromClass(root.class),root.window!=nil,root.hidden,TEVideoControlPoster(object)!=nil,[count isKindOfClass:NSNumber.class],[count isKindOfClass:NSNumber.class]&&[count unsignedLongLongValue]>0]);}NSUInteger visible=0,bound=0,ready=0,verified=0;for(id view in TEVideoConfigViews.allObjects){UIView *root=TEVideoCounterRoot(view);if(!root.window||root.hidden)continue;visible++;NSString *poster=[view isKindOfClass:UIView.class]?(objc_getAssociatedObject(view,&TEInlineVideoPosterKey)?:TEVideoMediaPoster(TEVideoObjectGetter(view,@"mediaEntity"))):TEVideoControlPoster(view);if(poster)bound++;NSString *display=TEVideoConfigDisplay(poster,NO);if(display){ready++;if(TEVideoViewContainsText(root,TEVideoConfigLocalized(display),0))verified++;}}pthread_mutex_lock(&TEVideoConfigLock);NSUInteger records=TEVideoConfigRecords.count,pending=TEVideoConfigPending;pthread_mutex_unlock(&TEVideoConfigLock);Log([NSString stringWithFormat:@"video-config visible=%lu bound=%lu ready=%lu verified_labels=%lu records=%lu pending=%lu",(unsigned long)visible,(unsigned long)bound,(unsigned long)ready,(unsigned long)verified,(unsigned long)records,(unsigned long)pending]);}
static void TEVideoVerifyNotification(CFNotificationCenterRef center,void *observer,CFStringRef name,const void *object,CFDictionaryRef info){dispatch_async(dispatch_get_main_queue(),^{TEVideoVerifyVisible();});}
#endif
static void TEInstallVideoConfigCompat(void){
 TEVideoConfigViews=[NSHashTable weakObjectsHashTable];
 struct{const char *cls,*sel;unsigned args;char result;IMP replacement;IMP *original;}hooks[]={
 {"T1StatusExperimentation","shouldShowVideoViewCountForStatus:",3,'B',(IMP)TEVideoEligibility,(IMP *)&TEOrigVideoEligibility},
 {"T1StatusPhotoVideoDetailsView","_t1_stringForViewCount:",3,'@',(IMP)TEVideoDetailsString,(IMP *)&TEOrigVideoDetailsString},
 {"T1NativeVideoCell","_t1_updateDetailsView",2,'v',(IMP)TEVideoCellDetails,(IMP *)&TEOrigVideoCellDetails},
 {"T1InlineMediaView","updateWithViewModel:viewCountsEnabled:",4,'v',(IMP)TEInlineVideoUpdate,(IMP *)&TEOrigInlineVideoUpdate},
 {"T1TimeDurationPillView","setViewCount:inPrimaryLabel:",4,'v',(IMP)TEVideoPillCount,(IMP *)&TEOrigVideoPillCount},
 {"T1InlineMediaView","setTavPlayerView:",3,'v',(IMP)TEInlinePlayerView,(IMP *)&TEOrigInlinePlayerView},
 {"T1InlineMediaView","player:didUpdatePlaybackState:",4,'v',(IMP)TEInlinePlayerState,(IMP *)&TEOrigInlinePlayerState},
 {"TAVPlayerView","setPlayer:",3,'v',(IMP)TEPlayerViewPlayer,(IMP *)&TEOrigPlayerViewPlayer},
 {"TFNTwitterAVControlBar","setTavPlayer:",3,'v',(IMP)TEControlPlayer,(IMP *)&TEOrigControlPlayer},
 {"TFNTwitterAVControlBar","setViewCount:",3,'v',(IMP)TEControlCount,(IMP *)&TEOrigControlCount},
 {"TFNTwitterAVControlBar","_tfn_updatePlaybackState:",3,'v',(IMP)TEControlState,(IMP *)&TEOrigControlState}};
 NSUInteger installed=0;for(NSUInteger i=0;i<sizeof(hooks)/sizeof(hooks[0]);i++){Class cls=objc_lookUpClass(hooks[i].cls);SEL selector=sel_registerName(hooks[i].sel);Method method=cls?class_getInstanceMethod(cls,selector):NULL;char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));if(method&&type[0]==hooks[i].result&&method_getNumberOfArguments(method)==hooks[i].args){MSHookMessageEx(cls,selector,hooks[i].replacement,hooks[i].original);installed++;}}
 Log([NSString stringWithFormat:@"native-ui formatted video-count hooks=%lu",(unsigned long)installed]);
#ifdef TE_SCROLL_FRAME_PROBE
 CFNotificationCenterAddObserver(CFNotificationCenterGetDarwinNotifyCenter(),NULL,TEVideoVerifyNotification,CFSTR("org.tweetenabler.compatibility.inspect-video"),NULL,CFNotificationSuspensionBehaviorDeliverImmediately);
#endif
}
#endif
