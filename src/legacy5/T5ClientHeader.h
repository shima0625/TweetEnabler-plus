// x-client-transaction-id for iOS 5/6, computed natively.
//
// 7.29.1 runs X's public generator script in a WKWebView. iOS 6 has no
// WKWebView and its UIWebView cannot run that script, so this file computes
// the same value directly, following the XClientTransaction algorithm
// (see HeaderRuntime/XClientTransaction-LICENSE.txt):
//   key        = <meta name="twitter-site-verification"> on https://x.com/
//   indices    = the four `x[N],16)` byte indices in the public generator
//   frames     = the four loading-x-anim SVGs on the same page
//   suffix     = "obfiowerehiring" + animation key
// Only public pages enter this file; account cookies never do.
#include <CommonCrypto/CommonDigest.h>
#include <math.h>

static const double T5HeaderEpoch=1682924400;
static pthread_mutex_t T5HeaderLock=PTHREAD_MUTEX_INITIALIZER;
static NSDictionary *T5HeaderMaterial; // key (NSData), suffix, created_at
static BOOL T5HeaderRunning;
static NSTimeInterval T5HeaderLastAttempt;
static NSString *const T5HeaderUA=@"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36";

static NSData *T5Base64Decode(NSString *text){
 static const char *alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
 NSMutableData *out=[NSMutableData data];uint32_t buffer=0;int bits=0;
 for(NSUInteger i=0;i<text.length;i++){
  unichar c=[text characterAtIndex:i];if(c=='=')break;
  const char *at=c<128?strchr(alphabet,(char)c):NULL;if(!at||!c)return nil;
  buffer=(buffer<<6)|(uint32_t)(at-alphabet);bits+=6;
  if(bits>=8){bits-=8;uint8_t byte=(uint8_t)(buffer>>bits);[out appendBytes:&byte length:1];}
 }
 return out;
}
static NSString *T5Base64Encode(NSData *data){
 static const char *alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
 const uint8_t *b=data.bytes;NSMutableString *out=[NSMutableString string];
 for(NSUInteger i=0;i<data.length;i+=3){
  uint32_t v=(uint32_t)b[i]<<16;NSUInteger n=data.length-i;
  if(n>1)v|=(uint32_t)b[i+1]<<8;if(n>2)v|=b[i+2];
  [out appendFormat:@"%c%c",alphabet[(v>>18)&63],alphabet[(v>>12)&63]];
  if(n>1)[out appendFormat:@"%c",alphabet[(v>>6)&63]];
  if(n>2)[out appendFormat:@"%c",alphabet[v&63]];
 }
 return out; // unpadded, like the web client
}

static NSArray *T5HeaderMatches(NSString *text,NSString *pattern){
 if(!text.length)return @[];
 NSRegularExpression *re=[NSRegularExpression regularExpressionWithPattern:pattern options:0 error:NULL];
 return [re matchesInString:text options:0 range:NSMakeRange(0,text.length)]?:@[];
}
static NSString *T5HeaderCapture(NSString *text,NSString *pattern,NSUInteger group){
 NSTextCheckingResult *m=T5HeaderMatches(text,pattern).firstObject;
 return m&&group<m.numberOfRanges&&[m rangeAtIndex:group].location!=NSNotFound?[text substringWithRange:[m rangeAtIndex:group]]:nil;
}
static BOOL T5HeaderAssetURL(NSURL *url){
 return [url.scheme isEqual:@"https"]&&[url.host isEqual:@"abs.twimg.com"]&&[url.path hasPrefix:@"/x-web/x-web/"]&&[url.path hasSuffix:@".js"]&&!url.query;
}
static NSString *T5HeaderFetch(NSURL *url){
 if(!url)return nil;
 NSMutableURLRequest *request=[NSMutableURLRequest requestWithURL:url cachePolicy:NSURLRequestReloadIgnoringLocalCacheData timeoutInterval:25];
 request.HTTPShouldHandleCookies=NO;
 [request setValue:T5HeaderUA forHTTPHeaderField:@"User-Agent"];
 [request setValue:@"1" forHTTPHeaderField:@"X-TweetEnabler-Internal"];
 [request setValue:[url.host isEqual:@"x.com"]?@"text/html":@"*/*" forHTTPHeaderField:@"Accept"];
 NSHTTPURLResponse *response=nil;NSError *error=nil;
 NSData *data=[NSURLConnection sendSynchronousRequest:request returningResponse:&response error:&error];
 if(error||response.statusCode!=200||!data.length||data.length>4*1024*1024)return nil;
 return [[NSString alloc]initWithData:data encoding:NSUTF8StringEncoding];
}

#pragma mark animation key

static double T5HeaderCalc(double a,double b,double m){return 3*a*(1-m)*(1-m)*m+3*b*(1-m)*m*m+m*m*m;}
static double T5HeaderCubic(const double *c,double t){
 if(t<=0){double g=0;if(c[0]>0)g=c[1]/c[0];else if(c[1]==0&&c[2]>0)g=c[3]/c[2];return g*t;}
 if(t>=1){double g=0;if(c[2]<1)g=(c[3]-1)/(c[2]-1);else if(c[2]==1&&c[0]<1)g=(c[1]-1)/(c[0]-1);return 1+g*(t-1);}
 double start=0,end=1,mid=0;
 while(start<end){
  mid=(start+end)/2;double x=T5HeaderCalc(c[0],c[2],mid);
  if(fabs(t-x)<0.00001)return T5HeaderCalc(c[1],c[3],mid);
  if(x<t)start=mid;else end=mid;
 }
 return T5HeaderCalc(c[1],c[3],mid);
}
static double T5HeaderRound2(double v){return round(v*100)/100;}
// Number.prototype.toString(16) as the generator uses it.
static NSString *T5HeaderFloatHex(double x){
 NSMutableString *digits=[NSMutableString string];
 long long quotient=(long long)x;double fraction=x-(double)quotient;
 while(quotient>0){
  long long next=(long long)(x/16);int remainder=(int)(x-(double)next*16);
  [digits insertString:[NSString stringWithFormat:@"%c",remainder>9?'A'+remainder-10:'0'+remainder] atIndex:0];
  x=(double)next;quotient=next;
 }
 if(fraction==0)return digits;
 [digits appendString:@"."];
 int guard=0;
 while(fraction>0&&guard++<64){fraction*=16;int integer=(int)fraction;fraction-=integer;[digits appendFormat:@"%c",integer>9?'A'+integer-10:'0'+integer];}
 return digits;
}
static NSString *T5AnimationKey(NSData *keyBytes,NSArray *indices,NSString *svg){
 const uint8_t *k=keyBytes.bytes;
 if(indices.count<2)return nil;
 for(NSNumber *i in indices)if([i unsignedIntegerValue]>=keyBytes.length)return nil;
 NSArray *paths=T5HeaderMatches(svg,@"<path\\b[^>]*\\bd=\"([^\"]+)\"");
 if(paths.count<2)return nil;
 NSString *d=[svg substringWithRange:[paths[1] rangeAtIndex:1]];
 if(d.length<=9)return nil;
 NSArray *segments=[[d substringFromIndex:9]componentsSeparatedByString:@"C"];
 NSUInteger rowIndex=k[[indices[0]unsignedIntegerValue]]%16;
 if(rowIndex>=segments.count)return nil;
 NSMutableArray *row=[NSMutableArray array];
 NSScanner *scanner=[NSScanner scannerWithString:segments[rowIndex]];
 NSCharacterSet *digits=NSCharacterSet.decimalDigitCharacterSet;
 while(!scanner.isAtEnd){[scanner scanUpToCharactersFromSet:digits intoString:NULL];NSInteger value;if([scanner scanInteger:&value])[row addObject:@(labs((long)value))];}
 if(row.count<11)return nil;
 double frameTime=1;for(NSUInteger i=1;i<indices.count;i++)frameTime*=k[[indices[i]unsignedIntegerValue]]%16;
 double tenth=frameTime/10,rounded=floor(tenth);if(tenth-rounded>=0.5)rounded=ceil(tenth);
 double target=rounded*10/4096.0;
 double from[3],to[3];for(int i=0;i<3;i++){from[i]=[row[i]doubleValue];to[i]=[row[i+3]doubleValue];}
 double toRotation=floor([row[6]doubleValue]*(360.0-60.0)/255+60.0);
 double curves[4];for(int i=0;i<4;i++){double v=[row[7+i]doubleValue],min=(i%2)?-1.0:0.0;curves[i]=T5HeaderRound2(v*(1.0-min)/255+min);}
 double value=T5HeaderCubic(curves,target);
 NSMutableString *out=[NSMutableString string];
 for(int i=0;i<3;i++){double c=from[i]*(1-value)+to[i]*value;if(c<0)c=0;[out appendFormat:@"%lx",(long)floor(c+0.5)];}
 double rad=(toRotation*value)*M_PI/180.0;
 double matrix[4]={cos(rad),-sin(rad),sin(rad),cos(rad)};
 for(int i=0;i<4;i++){
  double r=fabs(T5HeaderRound2(matrix[i]));
  NSString *hex=T5HeaderFloatHex(r);
  [out appendString:[hex hasPrefix:@"."]?[@"0" stringByAppendingString:hex].lowercaseString:hex.length?hex:@"0"];
 }
 [out appendString:@"00"];
 return [[out stringByReplacingOccurrencesOfString:@"." withString:@""]stringByReplacingOccurrencesOfString:@"-" withString:@""];
}

#pragma mark bootstrap

static NSString *T5HeaderCachePath(void){return [NSSearchPathForDirectoriesInDomains(NSCachesDirectory,NSUserDomainMask,YES).firstObject stringByAppendingPathComponent:@"TE5HeaderGenerator.plist"];}

// The generator's byte indices; the asset walk is slow, so keep the
// generator URL and indices for a day.
static NSArray *T5HeaderIndices(NSString *html){
 NSDictionary *cache=[NSDictionary dictionaryWithContentsOfFile:T5HeaderCachePath()];
 NSString *entry=T5HeaderCapture(html,@"https://abs\\.twimg\\.com/x-web/x-web/entry-client-[A-Za-z0-9_-]+\\.js",0);
 if([cache[@"entry"]isEqual:entry]&&[cache[@"indices"]isKindOfClass:NSArray.class]&&[cache[@"indices"]count]>=2&&NSDate.date.timeIntervalSince1970-[cache[@"created_at"]doubleValue]<86400)return cache[@"indices"];
 NSURL *entryURL=entry?[NSURL URLWithString:entry]:nil;
 if(!T5HeaderAssetURL(entryURL))return nil;
 NSString *entrySource=T5HeaderFetch(entryURL);
 NSMutableOrderedSet *paths=[NSMutableOrderedSet orderedSet];
 for(NSTextCheckingResult *m in T5HeaderMatches(entrySource,@"((?:\\./)?assets/[A-Za-z0-9_-]+\\.js)"))[paths addObject:[entrySource substringWithRange:[m rangeAtIndex:1]]];
 Log([NSString stringWithFormat:@"legacy5 header entry=%d source=%lu assets=%lu",entryURL!=nil,(unsigned long)entrySource.length,(unsigned long)paths.count]);
 if(!paths.count||paths.count>80)return nil;
 for(NSString *path in paths){
  NSURL *url=[[NSURL URLWithString:path relativeToURL:entryURL]absoluteURL];if(!T5HeaderAssetURL(url))continue;
  NSString *transport=T5HeaderFetch(url);
  NSRange header=[transport rangeOfString:@"x-client-transaction-id"];if(header.location==NSNotFound)continue;
  NSURL *generator=nil;
  for(NSTextCheckingResult *m in T5HeaderMatches(transport,@"import\\(([\"'`])([^\"'`]+\\.js)\\1\\)\\.then\\(.{0,100}?\\.default\\(\\)\\)")){
   if(m.range.location>=header.location)break;
   NSURL *candidate=[[NSURL URLWithString:[transport substringWithRange:[m rangeAtIndex:2]] relativeToURL:url]absoluteURL];
   if(T5HeaderAssetURL(candidate))generator=candidate;
  }
  if(!generator)continue;
  NSString *script=T5HeaderFetch(generator);
  Log([NSString stringWithFormat:@"legacy5 header transport=%lu generator=%@ script=%lu",(unsigned long)transport.length,generator.lastPathComponent,(unsigned long)script.length]);
  NSMutableArray *indices=[NSMutableArray array];
  for(NSTextCheckingResult *m in T5HeaderMatches(script,@"[A-Za-z_$]{1,2}\\[(\\d{1,2})\\],\\s*16\\)"))[indices addObject:@([[script substringWithRange:[m rangeAtIndex:1]]integerValue])];
  if(indices.count<2)continue;
  [@{@"entry":entry,@"indices":indices,@"created_at":@(NSDate.date.timeIntervalSince1970)} writeToFile:T5HeaderCachePath() atomically:YES];
  return indices;
 }
 return nil;
}
static NSDictionary *T5HeaderBuildMaterial(void){
 NSString *html=T5HeaderFetch([NSURL URLWithString:@"https://x.com/"]);
 NSString *meta=T5HeaderCapture(html,@"<meta\\b[^>]*name=[\"']twitter-site-verification[\"'][^>]*>",0);
 NSString *key=T5HeaderCapture(meta,@"content=[\"']([^\"']+)[\"']",1);
 NSData *keyBytes=key?T5Base64Decode(key):nil;
 NSArray *frames=T5HeaderMatches(html,@"<svg\\b[^>]*id=[\"']loading-x-anim-[0-9]+[\"'][\\s\\S]*?</svg>");
 if(keyBytes.length<16||keyBytes.length>128||frames.count!=4){Log(@"legacy5 header: public page metadata unavailable");return nil;}
 NSArray *indices=T5HeaderIndices(html);
 if(!indices){Log(@"legacy5 header: generator indices unavailable");return nil;}
 const uint8_t *k=keyBytes.bytes;
 NSString *svg=[html substringWithRange:[frames[k[5]%4]range]];
 NSString *animation=T5AnimationKey(keyBytes,indices,svg);
 if(!animation.length){Log(@"legacy5 header: animation key unavailable");return nil;}
 if([NSFileManager.defaultManager fileExistsAtPath:@"/var/mobile/Library/Preferences/com.himais0giiiin.twenabler.trace"]){
  [html writeToFile:[NSHomeDirectory() stringByAppendingPathComponent:@"Documents/te5_home.html"] atomically:YES encoding:NSUTF8StringEncoding error:NULL];
  Log([NSString stringWithFormat:@"legacy5 header indices=%@ animation=%@",[indices componentsJoinedByString:@","],animation]);
 }
 return @{@"key":keyBytes,@"suffix":[@"obfiowerehiring" stringByAppendingString:animation],@"created_at":@(NSDate.date.timeIntervalSince1970)};
}
static void T5HeaderStart(void){
 pthread_mutex_lock(&T5HeaderLock);
 NSTimeInterval now=NSDate.date.timeIntervalSince1970;
 BOOL fresh=T5HeaderMaterial&&now-[T5HeaderMaterial[@"created_at"]doubleValue]<1800;
 if(T5HeaderRunning||fresh||now-T5HeaderLastAttempt<30){pthread_mutex_unlock(&T5HeaderLock);return;}
 T5HeaderRunning=YES;T5HeaderLastAttempt=now;
 pthread_mutex_unlock(&T5HeaderLock);
 dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT,0),^{@autoreleasepool{
  NSDictionary *material=T5HeaderBuildMaterial();
  pthread_mutex_lock(&T5HeaderLock);if(material)T5HeaderMaterial=material;T5HeaderRunning=NO;pthread_mutex_unlock(&T5HeaderLock);
  if(material)Log(@"legacy5 header ready");
 }});
}
// Waits up to `wait` seconds for the material (call off the main thread).
static NSDictionary *T5HeaderCurrent(NSTimeInterval wait){
 T5HeaderStart();
 NSDate *limit=[NSDate dateWithTimeIntervalSinceNow:wait];
 while(1){
  pthread_mutex_lock(&T5HeaderLock);NSDictionary *material=T5HeaderMaterial;BOOL running=T5HeaderRunning;pthread_mutex_unlock(&T5HeaderLock);
  if(material&&NSDate.date.timeIntervalSince1970-[material[@"created_at"]doubleValue]<3600)return material;
  if(!running||[limit timeIntervalSinceNow]<=0)return nil;
  usleep(100000);
 }
}
static NSString *T5ClientHeader(NSDictionary *material,NSString *method,NSString *path){
 NSData *key=material[@"key"];NSString *suffix=material[@"suffix"];
 if(!key.length||!suffix.length||!path.length)return nil;
 uint32_t time=(uint32_t)floor(NSDate.date.timeIntervalSince1970-T5HeaderEpoch);
 NSString *input=[NSString stringWithFormat:@"%@!%@!%u%@",method.uppercaseString?:@"GET",path,time,suffix];
 NSData *plain=[input dataUsingEncoding:NSUTF8StringEncoding];uint8_t digest[CC_SHA256_DIGEST_LENGTH];CC_SHA256(plain.bytes,(CC_LONG)plain.length,digest);
 NSMutableData *payload=[NSMutableData dataWithData:key];
 uint8_t clock[4]={(uint8_t)time,(uint8_t)(time>>8),(uint8_t)(time>>16),(uint8_t)(time>>24)};
 [payload appendBytes:clock length:4];[payload appendBytes:digest length:16];uint8_t extra=3;[payload appendBytes:&extra length:1];
 uint8_t random=(uint8_t)arc4random_uniform(256);
 NSMutableData *wire=[NSMutableData dataWithLength:payload.length+1];uint8_t *out=wire.mutableBytes;const uint8_t *in=payload.bytes;
 out[0]=random;for(NSUInteger i=0;i<payload.length;i++)out[i+1]=in[i]^random;
 return T5Base64Encode(wire);
}
