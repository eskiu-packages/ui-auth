// The window a provider came back to: gives its address to the page that opened it and closes.
export function setup() {
  const query = new URLSearchParams(location.search);
  const state = query.get('state');
  let waited = null;
  try { waited = localStorage.getItem('eskiu-auth'); } catch (e) {}
  if (!state || state !== waited) return;
  const channel = new BroadcastChannel('eskiu-auth');
  channel.postMessage({state, link: location.href});
  // Neither the history nor a reload keeps the code.
  history.replaceState(null, '', location.pathname);
  setTimeout(() => { channel.close(); window.close(); }, 50);
}
