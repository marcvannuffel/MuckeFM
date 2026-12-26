// a link to a place that is folded away opens it: the place itself, and what it lies in
function openTarget() {
  const at = location.hash.length > 1 && document.getElementById(decodeURIComponent(location.hash.slice(1)));
  if (!at) return;
  let shut = false;
  for (let d = at.closest('details'); d; d = d.parentElement.closest('details')) if (!d.open) shut = d.open = true;
  if (shut) at.scrollIntoView();
}
addEventListener('hashchange', openTarget);
document.addEventListener('click', e => { if (e.target.closest('a[href^="#"]')) setTimeout(openTarget); });   // (the same link again, after it was shut)
openTarget();
