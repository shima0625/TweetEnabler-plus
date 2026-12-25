// Runs on a device: legacy5-stream-tests <mode> <operation> <raw response>...
//   compare  the streamed conversion must equal the whole-tree one
//   full / stream  convert only, and report the peak resident size
#include <pthread.h>
#include <CommonCrypto/CommonDigest.h>
#include <mach/mach.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#import <Foundation/Foundation.h>
#import <objc/message.h>
#import <objc/runtime.h>
static NSString *const NativeBearer=@"";static NSString *const AppliedKey=@"x";
static NSString *LogPath;static pthread_mutex_t LogLock=PTHREAD_MUTEX_INITIALIZER;
#import "../src/AsyncLog.h"
#import "../src/standalone/LoginResponse.h"
#import "../src/standalone/WebSessionStore.h"
#import "../src/ListCompat.h"
#import "../src/RESTReadPolicy.h"
#import "../src/RESTContracts.h"
#import "../src/FlatResultsCompat.h"
#import "../src/legacy5/T5Legacy.h"
#import "../src/legacy5/T5Direct.h"
static NSUInteger PeakKB(void){struct mach_task_basic_info i;mach_msg_type_number_t n=MACH_TASK_BASIC_INFO_COUNT;task_info(mach_task_self(),MACH_TASK_BASIC_INFO,(task_info_t)&i,&n);return (NSUInteger)(i.resident_size_max/1024);}
static NSArray *Full(NSData *d,NSString *op){id j=[NSJSONSerialization JSONObjectWithData:d options:0 error:NULL];if([op isEqual:@"TweetDetail"]){NSUInteger a=0,b=0;j=TEFlatDetailResults(j,0,&a,&b);}return T5DirectTimeline(j,op);}
int main(int argc,char **argv){@autoreleasepool{
 NSString *mode=@(argv[1]),*op=@(argv[2]);int bad=0;
 for(int i=3;i<argc;i++)@autoreleasepool{
  NSData *d=[NSData dataWithContentsOfFile:@(argv[i])];NSUInteger before=PeakKB();CFAbsoluteTime t=CFAbsoluteTimeGetCurrent();
  if([mode isEqual:@"compare"]){
   id skeleton=nil;NSArray *a=Full(d,op),*b=T5DirectTimelineData(d,op,nil,nil,&skeleton);BOOL same=a==b||[a isEqual:b];if(!same)bad++;
   // since_id: same ids in the same order, and everything newer unchanged.
   NSString *since=a.count>10?a[a.count/3][@"id_str"]:nil;unsigned long long floor=since?strtoull(since.UTF8String,NULL,10):0;NSArray *c=since?T5DirectTimelineData(d,op,since,@"99999999999999999999",NULL):nil;NSUInteger stubs=0;
   if(since){if(c.count!=a.count)bad++,puts("SINCE count differs");else for(NSUInteger k=0;k<a.count;k++){BOOL stub=[c[k]count]==1;stubs+=stub;if(![c[k][@"id_str"]isEqual:a[k][@"id_str"]]||(stub?strtoull([a[k][@"id_str"]UTF8String],NULL,10)>floor:![c[k]isEqual:a[k]])){bad++;puts("SINCE DIFFER");break;}}printf("since stubs=%lu\n",(unsigned long)stubs);}
   // Cut anywhere: never crash, never invent tweets.
   NSUInteger fuzz=0;for(NSUInteger n=d.length/2;n<d.length/2+400;n+=7)@autoreleasepool{if(T5DirectTimelineData([d subdataWithRange:NSMakeRange(0,n)],op,nil,nil,NULL).count)fuzz++;}
   printf("%s %s full=%lu stream=%lu skeleton=%lu truncated_accepted=%lu\n",same?"same":"DIFFER",argv[i],(unsigned long)a.count,(unsigned long)b.count,(unsigned long)(skeleton?[NSJSONSerialization dataWithJSONObject:skeleton options:0 error:NULL].length:0),(unsigned long)fuzz);
  }else{
   NSArray *r=[mode isEqual:@"full"]?Full(d,op):T5DirectTimelineData(d,op,argc>4&&i==3&&getenv("SINCE")?@(getenv("SINCE")):nil,@"1",NULL);
   printf("%s tweets=%lu ms=%.0f peak_growth_kb=%lu\n",mode.UTF8String,(unsigned long)r.count,(CFAbsoluteTimeGetCurrent()-t)*1000,(unsigned long)(PeakKB()-before));
  }
 }
 return bad?1:0;
}}
