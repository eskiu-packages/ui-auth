// <auth> on the web: the provider's page in a window of its own, which comes back to this same
// page's address; auth.mjs, in that window, hands the address over and closes it.
mergeInto(LibraryManager.library, {
  auth_native_origin__deps: ['$stringToNewUTF8'],
  auth_native_origin: function() { return stringToNewUTF8(location.origin + location.pathname); },
  auth_native_cancel: function() {
    const auth = Module.eskiuAuth;
    Module.eskiuAuth = null;
    if (!auth) return;
    auth.end();
    try { auth.window.close(); } catch (e) {}
  },
  auth_native_open__deps: ['auth_native_cancel'],
  auth_native_open: function(url, redirect, state, privateSession) {
    _auth_native_cancel();
    state = UTF8ToString(state);
    localStorage.setItem('eskiu-auth', state);
    const popup = window.open(UTF8ToString(url), '_blank', 'popup,width=480,height=720');
    if (!popup) { setTimeout(() => Module.uiEmit('auth', 'error the browser blocked the window')); return; }
    const channel = new BroadcastChannel('eskiu-auth');
    const auth = {window: popup, end() { clearInterval(timer); channel.close(); localStorage.removeItem('eskiu-auth'); }};
    const finish = (text) => {
      if (Module.eskiuAuth !== auth) return;
      Module.eskiuAuth = null;
      auth.end();
      Module.uiEmit('auth', text);
    };
    channel.onmessage = (event) => { if (event.data?.state === state) finish('link ' + event.data.link); };
    // A provider can cut the window off from this page, which then looks closed: it only counts
    // when the person is back here and nothing came in a moment.
    let closed = 0;
    const timer = setInterval(() => {
      closed = popup.closed && document.hasFocus() ? closed + 1 : 0;
      if (closed >= 4) finish('cancelled');
    }, 500);
    Module.eskiuAuth = auth;
  },
  biometric_native_kind: function() { return 0; },
  biometric_native_check: function() { setTimeout(() => Module.uiEmit('biometric', 'unavailable')); },
});
