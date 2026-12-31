(function () {
  "use strict";

  var REPO = "0xM4mba/m4mbatask";
  var API_URL = "https://api.github.com/repos/" + REPO + "/releases/latest";
  var RELEASES_PAGE = "https://github.com/" + REPO + "/releases/latest";
  var DOWNLOAD_PREFIX = "https://github.com/" + REPO + "/releases/download/";
  var THEME_KEY = "m4mbatask_web_theme";
  var SEEN_KEY = "m4mbatask_seen_version";

  function isSafeDownloadUrl(url) {
    return typeof url === "string" && url.indexOf(DOWNLOAD_PREFIX) === 0;
  }

  function isSafeReleaseUrl(url) {
    return (
      typeof url === "string" &&
      url.indexOf("https://github.com/" + REPO + "/releases") === 0
    );
  }

  // Theme switcher (interactive preview matching the app themes)
  function applyTheme(name) {
    var allowed = ["tokyo-night", "sakura", "cyberpunk", "eva01", "miku"];
    if (allowed.indexOf(name) === -1) {
      name = "tokyo-night";
    }
    document.documentElement.setAttribute("data-theme", name);
    var buttons = document.querySelectorAll("[data-set-theme]");
    for (var i = 0; i < buttons.length; i++) {
      var active = buttons[i].getAttribute("data-set-theme") === name;
      buttons[i].classList.toggle("active", active);
    }
    try {
      window.localStorage.setItem(THEME_KEY, name);
    } catch (e) {
      // Ignore storage errors in private mode
    }
  }

  function initTheme() {
    var saved = "tokyo-night";
    try {
      saved = window.localStorage.getItem(THEME_KEY) || "tokyo-night";
    } catch (e) {
      saved = "tokyo-night";
    }
    applyTheme(saved);

    var buttons = document.querySelectorAll("[data-set-theme]");
    for (var i = 0; i < buttons.length; i++) {
      buttons[i].addEventListener("click", function () {
        applyTheme(this.getAttribute("data-set-theme"));
      });
    }
  }

  function showUpdateBanner(tag) {
    var banner = document.getElementById("update-banner");
    var text = document.getElementById("update-banner-text");
    var closeBtn = document.getElementById("update-banner-close");
    if (!banner || !text || !closeBtn) return;

    var seen = "";
    try {
      seen = window.localStorage.getItem(SEEN_KEY) || "";
    } catch (e) {
      seen = "";
    }
    if (seen === tag) return;

    text.textContent = "M4mbaTask " + tag + " is now available!";
    banner.classList.remove("hidden");

    closeBtn.addEventListener("click", function () {
      banner.classList.add("hidden");
      try {
        window.localStorage.setItem(SEEN_KEY, tag);
      } catch (e) {
        // Ignore storage errors
      }
    });
  }

  function fetchLatestRelease() {
    var versionLabel = document.getElementById("version-label");
    var meta = document.getElementById("release-meta");
    var dlAppImage = document.getElementById("dl-appimage");
    var dlDeb = document.getElementById("dl-deb");
    var notesCard = document.getElementById("release-notes-card");
    var notesTitle = document.getElementById("notes-title");
    var notesBody = document.getElementById("release-notes-body");
    var notesLink = document.getElementById("notes-link");

    fetch(API_URL, {
      method: "GET",
      headers: { Accept: "application/vnd.github+json" },
      cache: "no-store"
    })
      .then(function (res) {
        if (!res.ok) throw new Error("Release fetch status " + res.status);
        return res.json();
      })
      .then(function (data) {
        var tag = typeof data.tag_name === "string" ? data.tag_name : "latest";
        var published =
          typeof data.published_at === "string"
            ? data.published_at.slice(0, 10)
            : "";

        if (versionLabel) {
          versionLabel.textContent = "Latest: " + tag;
        }
        if (meta) {
          meta.textContent = published
            ? "Latest release " + tag + " · Published " + published
            : "Latest release " + tag;
        }

        // Map assets safely (strict URL prefix validation)
        if (Array.isArray(data.assets)) {
          for (var i = 0; i < data.assets.length; i++) {
            var asset = data.assets[i];
            if (!asset || typeof asset.name !== "string") continue;
            var url = asset.browser_download_url;
            if (!isSafeDownloadUrl(url)) continue;

            if (asset.name.toLowerCase().endsWith(".appimage") && dlAppImage) {
              dlAppImage.setAttribute("href", url);
              dlAppImage.textContent = "Download " + tag + " .AppImage";
            } else if (asset.name.toLowerCase().endsWith(".deb") && dlDeb) {
              dlDeb.setAttribute("href", url);
              dlDeb.textContent = "Download " + tag + " .deb";
              var installCmd = document.getElementById("install-cmd");
              if (installCmd) {
                installCmd.textContent = "sudo apt install ./" + asset.name;
              }
            }
          }
        }

        // Render release notes safely with textContent (zero innerHTML)
        if (notesCard && notesBody && notesTitle) {
          var bodyText =
            typeof data.body === "string" ? data.body.trim() : "";
          if (bodyText.length > 0) {
            notesTitle.textContent = "What's new in " + tag;
            notesBody.textContent = bodyText;
            if (notesLink && isSafeReleaseUrl(data.html_url)) {
              notesLink.setAttribute("href", data.html_url);
            }
            notesCard.classList.remove("hidden");
          }
        }

        showUpdateBanner(tag);
      })
      .catch(function () {
        if (meta) {
          meta.textContent =
            "Download the latest build directly from GitHub Releases.";
        }
        if (dlAppImage) dlAppImage.setAttribute("href", RELEASES_PAGE);
        if (dlDeb) dlDeb.setAttribute("href", RELEASES_PAGE);
      });
  }

  function initCopyButton() {
    var btn = document.getElementById("copy-cmd-btn");
    var cmd = document.getElementById("install-cmd");
    if (!btn || !cmd) return;
    btn.addEventListener("click", function () {
      var text = cmd.textContent || "";
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(function () {
          btn.textContent = "Copied ✓";
          setTimeout(function () { btn.textContent = "Copy"; }, 1800);
        }).catch(function () {});
      }
    });
  }

  initTheme();
  initCopyButton();
  fetchLatestRelease();
})();
