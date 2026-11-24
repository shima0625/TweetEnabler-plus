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
static void TEBookmarkDiagnostic(id response,NSURLRequest *request){NSDictionary *s=TEBookmarkPageSummary(response,request);Log([NSString stringWithFormat:@"bookmark-page input_cursor=%@ instructions=%@ entries=%@ tweets=%@ unavailable=%@ bottom=%@ advanced=%@",s[@"input_cursor"],s[@"instructions"],s[@"entries"],s[@"tweets"],s[@"unavailable"],s[@"bottom"],s[@"advanced"]]);}
