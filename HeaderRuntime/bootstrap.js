(function () {
  function send(value) { window.webkit.messageHandlers.teHeaderBootstrap.postMessage(value); }
  function fail(error) { send({stage: 'error', reason: String(error && error.message || error).slice(0, 180)}); }
  window.onerror = function (message) { fail(message); };
  try {
    if (!window.TextEncoder) {
      window.TextEncoder = function () {};
      window.TextEncoder.prototype.encode = function (text) {
        var utf8 = unescape(encodeURIComponent(String(text))), out = new Uint8Array(utf8.length);
        for (var i = 0; i < utf8.length; i++) out[i] = utf8.charCodeAt(i);
        return out;
      };
    }
    var nativeSubtle = !!(window.crypto && window.crypto.subtle);
    if (!nativeSubtle) {
      var subtleShim = {digest: function (algorithm, data) {
        if (String(algorithm).toUpperCase() !== 'SHA-256') return Promise.reject(new Error('Unsupported digest'));
        return Promise.resolve(window.sha256.arrayBuffer(data));
      }};
      // Replace the whole object first: on iOS 10.3.3, patching only `subtle`
      // (TweetEnabler 1.0.1) produced a header that the service rejects.
      var originalCrypto = window.crypto;
      var cryptoShim = {
        getRandomValues: function (array) { return originalCrypto.getRandomValues(array); },
        subtle: subtleShim
      };
      try { Object.defineProperty(window, 'crypto', {value: cryptoShim, configurable: true}); } catch (e) {}
      // From TweetEnabler 1.0.1, for systems where `crypto` cannot be replaced.
      if (window.crypto !== cryptoShim) {
        var targets = [window.crypto, typeof Crypto !== 'undefined' ? Crypto.prototype : null];
        for (var t = 0; t < targets.length && !(window.crypto && window.crypto.subtle); t++) {
          if (!targets[t]) continue;
          try { Object.defineProperty(targets[t], 'subtle', {value: subtleShim, configurable: true}); } catch (e) {}
          if (!(window.crypto && window.crypto.subtle)) try { targets[t].subtle = subtleShim; } catch (e) {}
        }
        if (!(window.crypto && window.crypto.subtle)) throw new Error('crypto shim unavailable');
      }
    }
    var hashInput = null, originalEncode = window.TextEncoder.prototype.encode;
    window.TextEncoder.prototype.encode = function (text) {
      if (typeof text === 'string' && text.indexOf('GET!/1.1/account/settings.json!') === 0) hashInput = text;
      return originalEncode.call(this, text);
    };
    send({stage: 'capabilities', promise: typeof Promise === 'function', animate: typeof Element.prototype.animate === 'function', native_subtle: nativeSubtle});
    var source = window.__teGeneratorSource;
    var compiled = window.Babel.transform(source, {presets: [['env', {targets: {ios: '9'}, modules: false, useBuiltIns: false}]], sourceType: 'script', comments: false, compact: true}).code;
    (0, eval)(compiled);
    Promise.resolve(window.__teGenerator()).then(function (generate) {
      return generate('/1.1/account/settings.json', 'GET');
    }).then(function (header) {
      if (!hashInput || typeof header !== 'string') throw new Error('Incomplete public bootstrap result');
      send({stage: 'ready', method: 'GET', path: '/1.1/account/settings.json', key: window.__tePublicKey, hash_input: hashInput, header: header});
    }).catch(fail);
  } catch (error) { fail(error); }
})();
