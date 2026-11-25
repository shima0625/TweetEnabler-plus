// Shape-only diagnostics for the caller's own Bookmarks read. No extra request.
static id TEBookmarkStableCursorIDs(id value){
 if(![value isKindOfClass:NSDictionary.class]||![value[@"globalObjects"]isKindOfClass:NSDictionary.class])return value;
 id timeline=value[@"timeline"];if(![timeline isKindOfClass:NSDictionary.class]||![timeline[@"id"]isEqual:@"Bookmarks"]||![timeline[@"instructions"]isKindOfClass:NSArray.class])return value;
 NSMutableArray *instructions=nil;NSUInteger index=0;
 for(id instruction in timeline[@"instructions"]){id add=[instruction isKindOfClass:NSDictionary.class]?instruction[@"addEntries"]:nil;id page=[add isKindOfClass:NSDictionary.class]?add[@"entries"]:nil;NSMutableArray *entries=nil;NSUInteger row=0;
  if([page isKindOfClass:NSArray.class])for(id entry in page){id content=[entry isKindOfClass:NSDictionary.class]?entry[@"content"]:nil;id operation=[content isKindOfClass:NSDictionary.class]?content[@"operation"]:nil;id cursor=[operation isKindOfClass:NSDictionary.class]?operation[@"cursor"]:nil;id ident=[entry isKindOfClass:NSDictionary.class]?entry[@"entryId"]:nil;
   if([cursor isKindOfClass:NSDictionary.class]&&[cursor[@"cursorType"]isEqual:@"Bottom"]&&[cursor[@"value"]isKindOfClass:NSString.class]&&[cursor[@"value"]length]&&[ident isKindOfClass:NSString.class]&&[ident hasPrefix:@"cursor-bottom-"]&&![ident isEqual:@"cursor-bottom-0"]){if(!entries)entries=[page mutableCopy];NSMutableDictionary *copy=[entry mutableCopy];copy[@"entryId"]=@"cursor-bottom-0";entries[row]=copy;}row++;
  }
  if(entries){if(!instructions)instructions=[timeline[@"instructions"]mutableCopy];NSMutableDictionary *newAdd=[add mutableCopy],*newInstruction=[instruction mutableCopy];newAdd[@"entries"]=entries;newInstruction[@"addEntries"]=newAdd;instructions[index]=newInstruction;}index++;
 }
 if(!instructions)return value;NSMutableDictionary *out=[value mutableCopy],*newTimeline=[timeline mutableCopy];newTimeline[@"instructions"]=instructions;out[@"timeline"]=newTimeline;return out;
}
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
  id cursor=value[@"cursor"];id token=[cursor isKindOfClass:NSDictionary.class]?cursor[@"value"]?:cursor[@"cursor"]:nil;if([token isKindOfClass:NSString.class]&&[token length]){(*cursors)++;if([cursor[@"cursorType"]isEqual:@"Bottom"]||[cursor[@"cursorType"]isEqual:@"bottom"]||([value[@"top"]isKindOfClass:NSNumber.class]&&![value[@"top"]boolValue]))(*bottom)++;if([cursor[@"stopOnEmptyResponse"]isKindOfClass:NSNumber.class]&&[cursor[@"stopOnEmptyResponse"]boolValue])(*stop)++;}
  for(id key in value){if(!*budget)break;TEBookmarkLegacyShape(value[key],depth+1,budget,cursors,bottom,stop);}
 }else if([value isKindOfClass:NSArray.class])for(id item in value){if(!*budget)break;TEBookmarkLegacyShape(item,depth+1,budget,cursors,bottom,stop);}
}
static NSDictionary *TEBookmarkLegacySummary(id value){
 id timeline=[value isKindOfClass:NSDictionary.class]?value[@"timeline"]:nil;NSUInteger budget=4096,cursors=0,bottom=0,stop=0;TEBookmarkLegacyShape(timeline,0,&budget,&cursors,&bottom,&stop);
 NSUInteger bottomEntries=0,entries=0;id instructions=[timeline isKindOfClass:NSDictionary.class]?timeline[@"instructions"]:nil;
 if([instructions isKindOfClass:NSArray.class])for(id instruction in instructions){id add=[instruction isKindOfClass:NSDictionary.class]?instruction[@"addEntries"]:nil;id page=[add isKindOfClass:NSDictionary.class]?add[@"entries"]:nil;if([page isKindOfClass:NSArray.class])for(id entry in page){if(![entry isKindOfClass:NSDictionary.class])continue;entries++;id ident=entry[@"entryId"];if([ident isKindOfClass:NSString.class]&&[ident hasPrefix:@"cursor-bottom-"])bottomEntries++;}}
 return @{@"cursors":@(cursors),@"bottom":@(bottom),@"stop_empty":@(stop),@"budget_left":@(budget),@"entries":@(entries),@"bottom_entries":@(bottomEntries),@"bookmarks":@([timeline isKindOfClass:NSDictionary.class]&&[timeline[@"id"]isEqual:@"Bookmarks"])};
}
static id (*TEBookmarkOrigJSON)(id,SEL,NSData *,NSJSONReadingOptions,NSError **);
static id TEBookmarkJSON(id self,SEL cmd,NSData *data,NSJSONReadingOptions options,NSError **error){
 id value=TEBookmarkOrigJSON(self,cmd,data,options,error);
 id normalized=TEBookmarkStableCursorIDs(value);if(normalized!=value){value=normalized;Log(@"bookmark-native stable_bottom_id=1");}
 pthread_mutex_lock(&LogLock);BOOL inspect=NSDate.date.timeIntervalSince1970<TEBookmarkProbeUntil;pthread_mutex_unlock(&LogLock);
 if(inspect&&[data isKindOfClass:NSData.class]&&data.length<4*1024*1024&&[value isKindOfClass:NSDictionary.class]&&value[@"timeline"]){NSDictionary *s=TEBookmarkLegacySummary(value);id statuses=value[@"globalObjects"];statuses=[statuses isKindOfClass:NSDictionary.class]?statuses[@"tweets"]:nil;Log([NSString stringWithFormat:@"bookmark-native nearby_read=1 legacy_json=1 bookmarks=%@ cursors=%@ bottom=%@ stop_empty=%@ budget_left=%@ entries=%@ bottom_entries=%@ tweets=%lu",s[@"bookmarks"],s[@"cursors"],s[@"bottom"],s[@"stop_empty"],s[@"budget_left"],s[@"entries"],s[@"bottom_entries"],(unsigned long)([statuses isKindOfClass:NSDictionary.class]?[statuses count]:0)]);}
 return value;
}
static void TEInstallBookmarkBuilderProbe(void){Class cls=object_getClass(NSJSONSerialization.class);SEL sel=@selector(JSONObjectWithData:options:error:);Method method=class_getInstanceMethod(cls,sel);char type[8]={0};if(method)method_getReturnType(method,type,sizeof(type));if(method&&type[0]=='@'&&method_getNumberOfArguments(method)==5){MSHookMessageEx(cls,sel,(IMP)TEBookmarkJSON,(IMP *)&TEBookmarkOrigJSON);Log(@"bookmark-native json_probe=1");}}
