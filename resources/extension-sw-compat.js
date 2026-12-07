// Angy compatibility shim for Qt WebEngine's partial WebExtensions API.
// It is loaded before an extension's own service worker script and fills in
// the APIs that Qt WebEngine does not expose.  Nothing here replaces an API
// that already works.

(function () {
  'use strict';

  const api = (typeof chrome !== 'undefined') ? chrome : globalThis.browser;
  if (!api) { return; }

  // Record worker failures so extension pages (and Angy) can surface them.
  try {
    self.addEventListener('error', event => {
      try {
        chrome.storage.local.set({
          angySwError: String(event.message || event.error || event),
        });
      } catch (_) {}
    });
    self.addEventListener('unhandledrejection', event => {
      try {
        chrome.storage.local.set({
          angySwRejection: String(event.reason || event),
        });
      } catch (_) {}
    });
  } catch (_) {}

  // Qt WebEngine reports an empty origin for messages sent by an extension's
  // own pages.  Extensions such as Privacy Badger compare the origin with
  // chrome.runtime.getURL('') and reject their own UI messages otherwise.
  // Normalize the sender before the extension's listeners see it.
  try {
    if (api.runtime && api.runtime.onMessage) {
      const event = api.runtime.onMessage;
      const originalAdd = event.addListener.bind(event);
      const normalizeSender = sender => {
        try {
          if (sender && sender.id && typeof sender.url === 'string'
              && sender.url.indexOf('chrome-extension://' + sender.id + '/') === 0
              && sender.origin !== 'chrome-extension://' + sender.id) {
            const copy = {};
            for (const key of Object.keys(sender)) { copy[key] = sender[key]; }
            copy.origin = 'chrome-extension://' + sender.id;
            return copy;
          }
        } catch (_) {}
        return sender;
      };
      const addListener = function (listener) {
        return originalAdd(function (message, sender, sendResponse) {
          return listener(message, normalizeSender(sender), sendResponse);
        });
      };
      try {
        Object.defineProperty(event, 'addListener', {
          configurable: true,
          value: addListener,
        });
      } catch (_) {
        try { event.addListener = addListener; } catch (_) {}
      }
    }
  } catch (_) {}

  const makeEvent = () => {
    const listeners = [];
    return {
      addListener(listener) {
        if (typeof listener === 'function' && listeners.indexOf(listener) < 0) {
          listeners.push(listener);
        }
      },
      removeListener(listener) {
        const i = listeners.indexOf(listener);
        if (i >= 0) { listeners.splice(i, 1); }
      },
      hasListener(listener) { return listeners.indexOf(listener) >= 0; },
      hasListeners() { return listeners.length > 0; },
    };
  };

  const define = (target, name, value) => {
    if (!target || target[name] !== undefined) { return; }
    try { target[name] = value; } catch (_) {}
  };

  // chrome.permissions is missing entirely.
  if (!api.permissions) {
    api.permissions = {
      contains: () => Promise.resolve(true),
      request: () => Promise.resolve(true),
      remove: () => Promise.resolve(true),
      getAll: () => Promise.resolve({ permissions: [], origins: [] }),
      onAdded: makeEvent(),
      onRemoved: makeEvent(),
    };
  } else {
    define(api.permissions, 'onAdded', makeEvent());
    define(api.permissions, 'onRemoved', makeEvent());
  }

  // chrome.commands is missing entirely.
  if (!api.commands) {
    api.commands = {
      getAll: () => Promise.resolve([]),
      update: () => Promise.resolve(),
      onCommand: makeEvent(),
    };
  } else {
    define(api.commands, 'onCommand', makeEvent());
  }

  // chrome.action is missing entirely.  Extensions call it while starting up
  // to restore their badge state.
  if (!api.action) {
    api.action = {
      setBadgeText: () => Promise.resolve(),
      setBadgeBackgroundColor: () => Promise.resolve(),
      setBadgeTextColor: () => Promise.resolve(),
      setIcon: () => Promise.resolve(),
      setTitle: () => Promise.resolve(),
      setPopup: () => Promise.resolve(),
      getPopup: () => Promise.resolve(''),
      getTitle: () => Promise.resolve(''),
      getBadgeText: () => Promise.resolve(''),
      getBadgeBackgroundColor: () => Promise.resolve([0, 0, 0, 0]),
      openPopup: () => Promise.resolve(),
      onClicked: makeEvent(),
    };
  }

  // Some tab lifecycle events are not exposed.
  if (api.tabs) {
    for (const name of ['onCreated', 'onRemoved', 'onUpdated', 'onActivated', 'onReplaced']) {
      define(api.tabs, name, makeEvent());
    }
  }

  const respond = (value, callback) => {
    if (typeof callback === 'function') {
      setTimeout(() => callback(value), 0);
      return undefined;
    }
    return Promise.resolve(value);
  };
  const fakeTab = id => ({
    id: typeof id === 'number' ? id : 1,
    index: 0,
    windowId: 1,
    active: true,
    highlighted: true,
    selected: true,
    pinned: false,
    status: 'complete',
    url: '',
    title: '',
    incognito: false,
  });

  if (api.tabs) {
    define(api.tabs, 'TAB_ID_NONE', -1);
    define(api.tabs, 'query', (queryInfo, callback) => {
      const list = queryInfo && queryInfo.active ? [ fakeTab() ] : [];
      return respond(list, callback);
    });
    define(api.tabs, 'get', (tabId, callback) => respond(fakeTab(tabId), callback));
    define(api.tabs, 'create', (createProperties, callback) => {
      return respond(fakeTab(), callback);
    });
    define(api.tabs, 'reload', (tabId, reloadProperties, callback) => {
      if (typeof reloadProperties === 'function') { callback = reloadProperties; }
      return respond(undefined, callback);
    });
    define(api.tabs, 'sendMessage', (tabId, message, options, callback) => {
      if (typeof options === 'function') { callback = options; }
      return respond(undefined, callback);
    });
    define(api.tabs, 'remove', (tabIds, callback) => respond(undefined, callback));
  }

  // chrome.webNavigation is missing.  Extensions register its events while
  // starting up; the events themselves are not dispatched.
  if (!api.webNavigation) {
    api.webNavigation = {
      onBeforeNavigate: makeEvent(),
      onCommitted: makeEvent(),
      onDOMContentLoaded: makeEvent(),
      onCompleted: makeEvent(),
      onErrorOccurred: makeEvent(),
      onCreatedNavigationTarget: makeEvent(),
      onReferenceFragmentUpdated: makeEvent(),
      onHistoryStateUpdated: makeEvent(),
      onTabReplaced: makeEvent(),
      getFrame: () => Promise.resolve(null),
      getAllFrames: () => Promise.resolve([]),
    };
  }

  // chrome.webRequest is missing.  Registration must succeed even though Qt
  // does not deliver requests to extension listeners.
  if (!api.webRequest) {
    api.webRequest = {
      onBeforeRequest: makeEvent(),
      onBeforeSendHeaders: makeEvent(),
      onSendHeaders: makeEvent(),
      onHeadersReceived: makeEvent(),
      onResponseStarted: makeEvent(),
      onBeforeRedirect: makeEvent(),
      onCompleted: makeEvent(),
      onErrorOccurred: makeEvent(),
      handlerBehaviorChanged: () => Promise.resolve(),
      MAX_HANDLER_BEHAVIOR_CHANGED_CALLS_PER_10_MINUTES: 20,
      OnBeforeRequestOptions: { requestBody: 'requestBody' },
      OnBeforeSendHeadersOptions: {
        requestHeaders: 'requestHeaders',
        extraHeaders: 'extraHeaders',
        EXTRA_HEADERS: 'extraHeaders',
      },
      OnSendHeadersOptions: {
        requestHeaders: 'requestHeaders',
        extraHeaders: 'extraHeaders',
        EXTRA_HEADERS: 'extraHeaders',
      },
      OnHeadersReceivedOptions: {
        responseHeaders: 'responseHeaders',
        extraHeaders: 'extraHeaders',
        EXTRA_HEADERS: 'extraHeaders',
      },
      OnResponseStartedOptions: {
        responseHeaders: 'responseHeaders',
        extraHeaders: 'extraHeaders',
        EXTRA_HEADERS: 'extraHeaders',
      },
    };
  }

  if (api.runtime) {
    define(api.runtime, 'getPlatformInfo', callback => {
      return respond({ os: 'linux', arch: 'x86-64', nacl_arch: 'x86-64' }, callback);
    });
    define(api.runtime, 'getBrowserInfo', callback => {
      return respond({
        name: 'Chrome', vendor: 'Google', version: '140.0.0.0', buildID: '',
      }, callback);
    });
  }

  // chrome.scripting is missing.  Extensions that register content scripts
  // must still be able to finish their startup sequence.
  if (!api.scripting) {
    api.scripting = {
      getRegisteredContentScripts: () => Promise.resolve([]),
      registerContentScripts: () => Promise.resolve(),
      unregisterContentScripts: () => Promise.resolve(),
      updateContentScripts: () => Promise.resolve(),
      executeScript: () => Promise.resolve([]),
      insertCSS: () => Promise.resolve(),
      removeCSS: () => Promise.resolve(),
      ExecutionWorld: { MAIN: 'MAIN', ISOLATED: 'ISOLATED' },
    };
  } else {
    define(api.scripting, 'ExecutionWorld', { MAIN: 'MAIN', ISOLATED: 'ISOLATED' });
  }

  // Memory-backed storage.session fallback.
  if (api.storage && !api.storage.session) {
    const memory = Object.create(null);
    const select = keys => {
      if (keys === null || keys === undefined) { return Object.assign({}, memory); }
      if (typeof keys === 'string') { return { [keys]: memory[keys] }; }
      if (Array.isArray(keys)) {
        const out = {};
        for (const key of keys) { if (key in memory) { out[key] = memory[key]; } }
        return out;
      }
      if (typeof keys === 'object') {
        const out = {};
        for (const key of Object.keys(keys)) {
          out[key] = (key in memory) ? memory[key] : keys[key];
        }
        return out;
      }
      return {};
    };
    try {
      api.storage.session = {
        get: keys => Promise.resolve(select(keys)),
        set: items => {
          for (const key of Object.keys(items)) { memory[key] = items[key]; }
          return Promise.resolve();
        },
        remove: keys => {
          const list = Array.isArray(keys) ? keys : [ keys ];
          for (const key of list) { delete memory[key]; }
          return Promise.resolve();
        },
        clear: () => {
          for (const key of Object.keys(memory)) { delete memory[key]; }
          return Promise.resolve();
        },
        getKeys: () => Promise.resolve(Object.keys(memory)),
        setAccessLevel: () => Promise.resolve(),
      };
    } catch (_) {}
  }

  if (typeof globalThis.browser === 'undefined') {
    globalThis.browser = api;
  }

  // chrome.storage.sync / managed / area classes are not exposed by Qt.
  if (api.storage) {
    const withCallback = (promise, callback) => {
      if (typeof callback === 'function') {
        promise.then(value => callback(value));
        return undefined;
      }
      return promise;
    };
    if (!api.storage.sync && api.storage.local) {
      const local = api.storage.local;
      try {
        api.storage.sync = {
          get: (keys, callback) => withCallback(local.get(keys), callback),
          set: (items, callback) => withCallback(local.set(items), callback),
          remove: (keys, callback) => withCallback(local.remove(keys), callback),
          clear: callback => withCallback(local.clear(), callback),
          getBytesInUse: (keys, callback) => withCallback(Promise.resolve(0), callback),
        };
      } catch (_) {}
    }
    if (!api.storage.managed) {
      try {
        api.storage.managed = {
          get: (keys, callback) => respond({}, callback),
          set: (items, callback) => respond(undefined, callback),
          remove: (keys, callback) => respond(undefined, callback),
          clear: callback => respond(undefined, callback),
        };
      } catch (_) {}
    }
    if (api.storage.local) {
      define(api.storage.local, 'getBytesInUse', (keys, callback) => respond(0, callback));
    }
    define(api.storage, 'StorageArea', function StorageArea() {});
    define(api.storage, 'LocalStorageArea', function LocalStorageArea() {});
  }

  // Qt's declarativeNetRequest backend can leave promises pending forever
  // (updateEnabledRulesets never settles), which blocks extension startup.
  // Bound every call and fall back to a neutral result.
  const dnr = api.declarativeNetRequest;
  if (dnr) {
    const defaults = {
      getEnabledRulesets: () => [],
      getDynamicRules: () => [],
      getSessionRules: () => [],
      getDisabledRuleIds: () => [],
      getMatchedRules: () => ({ rulesMatchedInfo: [] }),
      getAvailableStaticRuleCount: () => 5000,
      isRegexSupported: () => ({ isSupported: true }),
      testMatchOutcome: () => ({ matchedRules: [] }),
      updateEnabledRulesets: () => undefined,
      updateDynamicRules: () => undefined,
      updateSessionRules: () => undefined,
      updateStaticRules: () => undefined,
      setExtensionActionOptions: () => undefined,
    };
    for (const name of Object.keys(defaults)) {
      const original = dnr[name];
      const fallback = defaults[name];
      if (typeof original !== 'function') { continue; }
      // Qt's native update* implementations can hang or crash on rules that
      // use features it does not implement.  Angy's own blocker handles
      // filtering, so keep these calls local and side-effect free.
      const localOnly = name.startsWith('update')
          || name === 'setExtensionActionOptions';
      // Extensions commonly use the legacy callback form
      // (updateDynamicRules(opts, callback)).  Qt only implements the
      // promise form, so accept both and always invoke the callback.
      const wrapped = function (...args) {
        let callback = null;
        if (args.length && typeof args[args.length - 1] === 'function') {
          callback = args.pop();
        }
        let result;
        if (localOnly) {
          result = Promise.resolve(fallback());
        } else {
          try {
            result = original.apply(dnr, args);
          } catch (_) {
            result = Promise.resolve(fallback());
          }
          if (!result || typeof result.then !== 'function') {
            result = Promise.resolve(result === undefined ? fallback() : result);
          } else {
            result = Promise.race([
              result,
              new Promise(resolve => setTimeout(() => resolve(fallback()), 600)),
            ]);
          }
        }
        if (callback) {
          result.then(value => {
            try { callback(value); } catch (_) {}
          });
          return undefined;
        }
        return result;
      };
      try {
        Object.defineProperty(dnr, name, {
          value: wrapped, configurable: true, writable: true,
        });
      } catch (_) {
        try { dnr[name] = wrapped; } catch (_) {}
      }
    }
  }
})();
