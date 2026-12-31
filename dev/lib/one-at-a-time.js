// one at a time: a film or a song that starts pauses the others
document.addEventListener('play', e => { for (const m of document.querySelectorAll('video,audio')) if (m !== e.target) m.pause(); }, true);
