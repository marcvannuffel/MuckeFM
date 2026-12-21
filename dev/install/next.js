// MuckeFM: once the firmware is in, step 2 (the instruments) lit and in view
(function () {
  var st = document.getElementById("status"), bar = document.getElementById("bar");
  new MutationObserver(function () {
    if (st.className === "ok" && bar && !document.documentElement.classList.contains("allrun") && +bar.value >= +bar.max) {
      var s3 = document.getElementById("s3"); s3.classList.add("now"); s3.scrollIntoView({ behavior: "smooth", block: "center" });
    }
  }).observe(st, { childList: true, characterData: true, subtree: true, attributes: true });
})();
