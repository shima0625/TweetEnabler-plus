#pragma once
// The share extension uploads with a background session. nsurlsessiond carries
// those out in its own process, where our NSURLProtocol does not exist, so the post
// would go to Twitter's old API unconverted. Use an ordinary session instead, and ask
// iOS to keep the extension running until the upload is done.
static NSURLSession *(*OrigShareSession)(id,SEL,NSURLSessionConfiguration *,id,NSOperationQueue *);
static char TEShareSessionKey;
static NSURLSession *TEShareSession(id self,SEL sel,NSURLSessionConfiguration *configuration,id delegate,NSOperationQueue *queue){
 BOOL background=configuration.identifier.length>0;
 Log([NSString stringWithFormat:@"share-session background=%d delegate=%@",background,NSStringFromClass([delegate class])]);
 if(!background)return OrigShareSession(self,sel,configuration,delegate,queue);
 NSURLSessionConfiguration *ordinary=NSURLSessionConfiguration.defaultSessionConfiguration;
 ordinary.HTTPAdditionalHeaders=configuration.HTTPAdditionalHeaders;
 NSURLSession *session=OrigShareSession(self,sel,ordinary,delegate,queue);
 objc_setAssociatedObject(session,&TEShareSessionKey,@YES,OBJC_ASSOCIATION_RETAIN);
 return session;
}
static void TEShareKeepRunning(NSURLSessionTask *task){
 NSMutableArray *expired=[NSMutableArray array];
 [NSProcessInfo.processInfo performExpiringActivityWithReason:@"Post upload" usingBlock:^(BOOL expiring){
  if(expiring){[expired addObject:@YES];Log(@"share-post time expired");return;}
  for(int i=0;i<1200&&!expired.count&&task.state!=NSURLSessionTaskStateCompleted;i++)usleep(100000);
  // The delegate still has to record the result.
  usleep(500000);
  NSHTTPURLResponse *response=[task.response isKindOfClass:NSHTTPURLResponse.class]?(NSHTTPURLResponse *)task.response:nil;
  Log([NSString stringWithFormat:@"share-post done state=%ld status=%ld error=%@/%ld",(long)task.state,(long)response.statusCode,task.error.domain,(long)task.error.code]);
 }];
}
static NSURLSessionUploadTask *TEShareTask(NSURLSession *session,NSURLSessionUploadTask *task,NSString *api){
 BOOL moved=objc_getAssociatedObject(session,&TEShareSessionKey)!=nil;
 Log([NSString stringWithFormat:@"share-upload api=%@ background=%d moved=%d host=%@ path=%@",api,session.configuration.identifier.length>0,moved,task.originalRequest.URL.host,task.originalRequest.URL.path]);
 if(moved&&task)TEShareKeepRunning(task);
 return task;
}
static NSURLSessionUploadTask *TEShareUploadFile(NSURLSession *s,SEL sel,NSURLRequest *r,NSURL *file){return TEShareTask(s,UploadFile(s,sel,r,file),@"file");}
static NSURLSessionUploadTask *TEShareUploadData(NSURLSession *s,SEL sel,NSURLRequest *r,NSData *body){return TEShareTask(s,UploadData(s,sel,r,body),@"data");}
static id (*OrigShareSL)(id,SEL,NSString *,NSInteger,NSURL *,NSDictionary *);
static id TEShareSL(id self,SEL sel,NSString *service,NSInteger method,NSURL *url,NSDictionary *parameters){
 Log([NSString stringWithFormat:@"share-slrequest method=%ld path=%@",(long)method,url.path]);return OrigShareSL(self,sel,service,method,url,parameters);
}
static void TEInstallShareExtension(void){
 TEInstallSessionHooks();
 IMP ignored=NULL;
 MSHookMessageEx(NSURLSession.class,@selector(uploadTaskWithRequest:fromFile:),(IMP)TEShareUploadFile,&ignored);
 MSHookMessageEx(NSURLSession.class,@selector(uploadTaskWithRequest:fromData:),(IMP)TEShareUploadData,&ignored);
 MSHookMessageEx(object_getClass(NSURLSession.class),@selector(sessionWithConfiguration:delegate:delegateQueue:),(IMP)TEShareSession,(IMP *)&OrigShareSession);
 Class social=NSClassFromString(@"SLRequest");
 if(social)MSHookMessageEx(object_getClass(social),NSSelectorFromString(@"requestForServiceType:requestMethod:URL:parameters:"),(IMP)TEShareSL,(IMP *)&OrigShareSL);
}
