// Shape-only diagnostics for the caller's own Bookmarks read. No extra request.
static NSDictionary *TEBookmarkPageSummary(id response,NSURLRequest *request){
 NSDictionary *vars=RequestVariables(request);id input=vars[@"cursor"];
 NSMutableArray *instructions=[NSMutableArray new];id data=[response isKindOfClass:NSDictionary.class]?response[@"data"]:nil;TEListFindInstructions(data,instructions,0);
 NSUInteger entries=0,tweets=0,unavailable=0;NSString *bottom=nil;
 for(id instruction in instructions){if(![instruction isKindOfClass:NSDictionary.class])continue;NSMutableArray *page=[NSMutableArray new];if([instruction[@"entries"]isKindOfClass:NSArray.class])[page addObjectsFromArray:instruction[@"entries"]];if([instruction[@"entry"]isKindOfClass:NSDictionary.class])[page addObject:instruction[@"entry"]];
  for(id entry in page){if(![entry isKindOfClass:NSDictionary.class])continue;entries++;id content=entry[@"content"];if(![content isKindOfClass:NSDictionary.class])continue;
   if([content[@"cursorType"]isEqual:@"Bottom"]&&[content[@"value"]isKindOfClass:NSString.class])bottom=content[@"value"];
   id item=[content[@"itemContent"]isKindOfClass:NSDictionary.class]?content[@"itemContent"]:content;id results=[item[@"tweet_results"]isKindOfClass:NSDictionary.class]?item[@"tweet_results"]:nil;id result=results[@"result"];
   if([result isKindOfClass:NSDictionary.class]){id tweet=[result[@"tweet"]isKindOfClass:NSDictionary.class]?result[@"tweet"]:result;if(TEListNumeric(tweet[@"rest_id"]))tweets++;else unavailable++;}else if(results)unavailable++;
  }
 }
 return @{@"input_cursor":@([input isKindOfClass:NSString.class]&&[input length]>0),@"instructions":@(instructions.count),@"entries":@(entries),@"tweets":@(tweets),@"unavailable":@(unavailable),@"bottom":@(bottom.length>0),@"advanced":@(bottom.length>0&&![bottom isEqual:input])};
}
static NSTimeInterval TEBookmarkProbeUntil;
static void TEBookmarkDiagnostic(id response,NSURLRequest *request){NSDictionary *s=TEBookmarkPageSummary(response,request);pthread_mutex_lock(&LogLock);TEBookmarkProbeUntil=NSDate.date.timeIntervalSince1970+5;pthread_mutex_unlock(&LogLock);Log([NSString stringWithFormat:@"bookmark-page input_cursor=%@ instructions=%@ entries=%@ tweets=%@ unavailable=%@ bottom=%@ advanced=%@",s[@"input_cursor"],s[@"instructions"],s[@"entries"],s[@"tweets"],s[@"unavailable"],s[@"bottom"],s[@"advanced"]]);}
static void TEBookmarkLegacyShape(id value,NSUInteger depth,NSUInteger *budget,NSUInteger *cursors,NSUInteger *bottom,NSUInteger *stop){
 if(depth>35||!*budget)return;(*budget)--;
 if([value isKindOfClass:NSDictionary.class]){
  id cursor=value[@"cursor"];if([cursor isKindOfClass:NSDictionary.class]&&[cursor[@"value"]isKindOfClass:NSString.class]&&[cursor[@"value"]length]){(*cursors)++;if([cursor[@"cursorType"]isEqual:@"Bottom"]||[cursor[@"cursorType"]isEqual:@"bottom"]||([value[@"top"]isKindOfClass:NSNumber.class]&&![value[@"top"]boolValue]))(*bottom)++;if([cursor[@"stopOnEmptyResponse"]isKindOfClass:NSNumber.class]&&[cursor[@"stopOnEmptyResponse"]boolValue])(*stop)++;}
  for(id key in value){if(!*budget)break;TEBookmarkLegacyShape(value[key],depth+1,budget,cursors,bottom,stop);}
 }else if([value isKindOfClass:NSArray.class])for(id item in value){if(!*budget)break;TEBookmarkLegacyShape(item,depth+1,budget,cursors,bottom,stop);}
}
#ifndef TE_TEST_BUILD
static id (*TEBookmarkOrigBuilder)(id,SEL,NSData *,id,NSError **);
static id TEBookmarkBuilder(id self,SEL cmd,NSData *data,id headers,NSError **error){
 pthread_mutex_lock(&LogLock);BOOL inspect=NSDate.date.timeIntervalSince1970<TEBookmarkProbeUntil;pthread_mutex_unlock(&LogLock);
 if(inspect&&[data isKindOfClass:NSData.class]&&data.length<4*1024*1024){id value=[NSJSONSerialization JSONObjectWithData:data options:0 error:NULL];NSUInteger budget=4096,cursors=0,bottom=0,stop=0;TEBookmarkLegacyShape(value,0,&budget,&cursors,&bottom,&stop);id statuses=[value isKindOfClass:NSDictionary.class]?value[@"globalObjects"]:nil;statuses=[statuses isKindOfClass:NSDictionary.class]?statuses[@"tweets"]:nil;Log([NSString stringWithFormat:@"bookmark-native nearby_read=1 json=%d cursors=%lu bottom=%lu stop_empty=%lu tweets=%lu",value!=nil,(unsigned long)cursors,(unsigned long)bottom,(unsigned long)stop,(unsigned long)([statuses isKindOfClass:NSDictionary.class]?[statuses count]:0)]);}
 return TEBookmarkOrigBuilder(self,cmd,data,headers,error);
}
static void TEInstallBookmarkBuilderProbe(void){Class cls=objc_lookUpClass("T1TwitterCS2URTTimelineResponseBuilder");SEL sel=sel_registerName("modelObjectWithJSONData:headerFields:error:");Method method=cls?class_getInstanceMethod(cls,sel):NULL;char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));if(method&&type[0]=='@'&&method_getNumberOfArguments(method)==5){MSHookMessageEx(cls,sel,(IMP)TEBookmarkBuilder,(IMP *)&TEBookmarkOrigBuilder);Log(@"bookmark-native builder_probe=1");}}
#endif
