// Angy compatibility script for extension pages (chrome-extension://).
// Qt WebEngine exposes chrome.i18n but its getMessage() always returns an
// empty string, which leaves extension option pages without any labels.
// Load the extension's own _locales data synchronously and answer from it.
// The script is a no-op on regular web pages.

(function () {
  'use strict';

  if (location.protocol !== 'chrome-extension:') { return; }
  if (!chrome || !chrome.i18n || !chrome.runtime) { return; }

  var language = 'en';
  try {
    language = chrome.i18n.getUILanguage() || 'en';
  } catch (_) {}

  var defaultLocale = 'en';
  try {
    var manifest = chrome.runtime.getManifest();
    if (manifest && manifest.default_locale) { defaultLocale = manifest.default_locale; }
  } catch (_) {}

  var candidates = [];
  var addCandidate = function (value) {
    if (value && candidates.indexOf(value) < 0) { candidates.push(value); }
  };
  addCandidate(language);
  addCandidate(language.split('-')[0]);
  addCandidate(defaultLocale);
  addCandidate('en');

  var messages = null;
  for (var i = 0; i < candidates.length; ++i) {
    try {
      var xhr = new XMLHttpRequest();
      xhr.open('GET', chrome.runtime.getURL('_locales/' + candidates[i] + '/messages.json'), false);
      xhr.send();
      if (xhr.status === 200) {
        messages = JSON.parse(xhr.responseText);
        break;
      }
    } catch (_) {}
  }
  if (!messages) { return; }

  var nativeGetMessage = chrome.i18n.getMessage.bind(chrome.i18n);

  var substitute = function (text, substitutions) {
    var values = substitutions === undefined
      ? []
      : (Array.isArray(substitutions) ? substitutions : [ substitutions ]);
    text = text.replace(/\$(\d)/g, function (match, index) {
      var value = values[Number(index) - 1];
      return value === undefined ? match : String(value);
    });
    return text.replace(/\$\$/g, '$');
  };

  var getMessage = function (name, substitutions) {
    if (name === '@@ui_locale') { return language; }
    if (name === '@@extension_id') {
      try { return chrome.runtime.id; } catch (_) { return ''; }
    }

    var entry = messages[name];
    if (!entry || typeof entry.message !== 'string') {
      var fallback = '';
      try { fallback = nativeGetMessage(name, substitutions) || ''; } catch (_) {}
      return fallback;
    }

    var text = entry.message;
    var placeholders = entry.placeholders;
    if (placeholders && typeof placeholders === 'object') {
      var values = substitutions === undefined
        ? []
        : (Array.isArray(substitutions) ? substitutions : [ substitutions ]);
      text = text.replace(/\$([A-Za-z0-9_]+)\$/g, function (match, key) {
        // Chrome matches placeholder names case-insensitively.
        var placeholder = placeholders[key]
          || placeholders[key.toLowerCase()]
          || placeholders[key.toUpperCase()];
        if (!placeholder || typeof placeholder.content !== 'string') { return match; }
        var content = placeholder.content;
        var index = /^\$(\d)$/.exec(content);
        if (!index) { return content; }
        var value = values[Number(index[1]) - 1];
        return value === undefined ? match : String(value);
      });
    }
    return substitute(text, substitutions);
  };

  try {
    Object.defineProperty(chrome.i18n, 'getMessage', {
      value: getMessage, configurable: true, writable: true,
    });
  } catch (_) {
    try { chrome.i18n.getMessage = getMessage; } catch (_) {}
  }

  // Some option pages request optional permissions.  Qt has no
  // chrome.permissions in page context either.
  if (!chrome.permissions) {
    try {
      chrome.permissions = {
        contains: function () { return Promise.resolve(true); },
        request: function () { return Promise.resolve(true); },
        remove: function () { return Promise.resolve(true); },
        getAll: function () { return Promise.resolve({ permissions: [], origins: [] }); },
      };
    } catch (_) {}
  }
})();
