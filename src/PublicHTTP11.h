#pragma once
// From TweetEnabler 1.0.1 (himais0giiiin, GPL-3.0). iOS 9's HTTP/2 code aborts the app
// when x.com answers with 103 Early Hints. CFHTTPStream only speaks HTTP/1.1.
#import <Foundation/Foundation.h>
#import <CFNetwork/CFNetwork.h>
// iOS 9.x only: iOS 8 does not use HTTP/2 here and iOS 10 handles the answer.
static BOOL TENeedsHTTP11(void) {
    return kCFCoreFoundationVersionNumber >= 1240.0 && kCFCoreFoundationVersionNumber <= 1299.0;
}
typedef struct {
    __unsafe_unretained NSMutableData *data;
    BOOL done;
    BOOL failed;
} TEHTTP11FetchState;
static void TEHTTP11StreamCallback(CFReadStreamRef stream, CFStreamEventType type,
                                   void *clientCallBackInfo) {
    TEHTTP11FetchState *state = (TEHTTP11FetchState *)clientCallBackInfo;
    if (type == kCFStreamEventHasBytesAvailable) {
        UInt8 chunk[16384];
        CFIndex n = CFReadStreamRead(stream, chunk, sizeof(chunk));
        if (n > 0) {
            if (state->data.length + (NSUInteger)n > 4 * 1024 * 1024) {
                state->failed = YES;
                state->done = YES;
            } else {
                [state->data appendBytes:chunk length:(NSUInteger)n];
            }
        } else if (n == 0) {
            state->done = YES;
        } else {
            state->failed = YES;
            state->done = YES;
        }
    } else if (type == kCFStreamEventEndEncountered) {
        state->done = YES;
    } else if (type == kCFStreamEventErrorOccurred) {
        state->failed = YES;
        state->done = YES;
    }
}
static NSString *TEFetchPublicHTTP11(NSURL *url) {
    CFHTTPMessageRef msg = CFHTTPMessageCreateRequest(kCFAllocatorDefault, CFSTR("GET"),
                                                      (__bridge CFURLRef)url, kCFHTTPVersion1_1);
    if (!msg) return nil;
    // CFHTTPReadStream does not auto-decompress gzip; request identity encoding.
    CFHTTPMessageSetHeaderFieldValue(msg, CFSTR("Accept-Encoding"), CFSTR("identity"));
    CFHTTPMessageSetHeaderFieldValue(
        msg, CFSTR("Accept"), [url.host isEqual:@"x.com"] ? CFSTR("text/html") : CFSTR("*/*"));
    CFHTTPMessageSetHeaderFieldValue(
        msg, CFSTR("User-Agent"),
        CFSTR("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) "
              "Chrome/130.0.0.0 Safari/537.36"));
    CFHTTPMessageSetHeaderFieldValue(msg, CFSTR("Connection"), CFSTR("close"));
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    CFReadStreamRef stream = CFReadStreamCreateForHTTPRequest(kCFAllocatorDefault, msg);
    CFRelease(msg);
    if (!stream) return nil;
    CFReadStreamSetProperty(stream, kCFStreamPropertyHTTPShouldAutoredirect, kCFBooleanFalse);
    CFReadStreamSetProperty(stream, kCFStreamPropertyHTTPAttemptPersistentConnection,
                            kCFBooleanFalse);
#pragma clang diagnostic pop
    NSMutableData *buffer = [NSMutableData data];
    TEHTTP11FetchState state = {buffer, NO, NO};
    CFStreamClientContext ctx = {0, &state, NULL, NULL, NULL};
    CFOptionFlags events = kCFStreamEventHasBytesAvailable | kCFStreamEventEndEncountered |
                           kCFStreamEventErrorOccurred;
    CFRunLoopRef rl = CFRunLoopGetCurrent();
    CFStringRef mode = CFSTR("TEPublicHTTP11FetchMode");
    CFReadStreamSetClient(stream, events, TEHTTP11StreamCallback, &ctx);
    CFReadStreamScheduleWithRunLoop(stream, rl, mode);
    NSData *resultData = nil;
    if (CFReadStreamOpen(stream)) {
        NSTimeInterval deadline = NSProcessInfo.processInfo.systemUptime + 25.0;
        while (!state.done) {
            NSTimeInterval remaining = deadline - NSProcessInfo.processInfo.systemUptime;
            if (remaining <= 0) {
                state.failed = YES;
                break;
            }
            CFRunLoopRunInMode(mode, remaining, true);
        }
        if (!state.failed && state.done && buffer.length > 0) {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
            CFHTTPMessageRef resp = (CFHTTPMessageRef)CFReadStreamCopyProperty(
                stream, kCFStreamPropertyHTTPResponseHeader);
#pragma clang diagnostic pop
            if (resp) {
                CFIndex status = CFHTTPMessageGetResponseStatusCode(resp);
                CFStringRef enc =
                    CFHTTPMessageCopyHeaderFieldValue(resp, CFSTR("Content-Encoding"));
                BOOL encodingOK = (!enc || CFStringCompare(enc, CFSTR("identity"),
                                                           kCFCompareCaseInsensitive) ==
                                               kCFCompareEqualTo);
                if (status == 200 && encodingOK) resultData = buffer;
                if (enc) CFRelease(enc);
                CFRelease(resp);
            }
        }
    }
    CFReadStreamSetClient(stream, kCFStreamEventNone, NULL, NULL);
    CFReadStreamUnscheduleFromRunLoop(stream, rl, mode);
    CFReadStreamClose(stream);
    CFRelease(stream);
    return resultData ? [[NSString alloc] initWithData:resultData encoding:NSUTF8StringEncoding]
                      : nil;
}
