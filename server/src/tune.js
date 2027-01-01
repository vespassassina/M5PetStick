// Plays ringtone text in the browser, read as core/song.cpp reads it.
document.querySelectorAll('[data-tune-form]').forEach(form => {
  const pick = form.pick, own = form.querySelector('[data-own]'), test = form.querySelector('[data-test]'), file = own.querySelector('[type=file]');
  let audio;
  const stop = () => { audio?.close(); audio = null; test.classList.remove('playing'); test.title = 'Hear it'; };
  pick.addEventListener('change', () => { stop(); own.hidden = pick.value !== ''; });
  file.addEventListener('change', () => file.files[0]?.text().then(t => form.tune.value = t));
  test.addEventListener('click', () => {
    if (audio) return stop();
    const text = (pick.value ? pick.selectedOptions[0].dataset.tune : form.tune.value).toLowerCase().split(':');
    if (text.length < 3) return form.tune.reportValidity();
    const head = Object.fromEntries(text[1].replace(/\s/g, '').split(',').map(p => p.split('=')));
    audio = new AudioContext();
    const out = audio.createGain(), osc = audio.createOscillator();
    out.gain.value = 0; osc.type = 'square'; osc.connect(out).connect(audio.destination);
    let at = audio.currentTime + 0.05;
    for (const note of text.slice(2).join(':').replace(/\s/g, '').split(',')) {
      const m = /^(\d*)([a-hp])(#?)(\.?)(\d?)(\.?)$/.exec(note);
      if (!m) continue;
      const len = 240 / (head.b || 63) / (m[1] || head.d || 4) * (m[4] || m[6] ? 1.5 : 1);
      if (m[2] !== 'p') {
        const step = { c: 0, d: 2, e: 4, f: 5, g: 7, a: 9, b: 11, h: 11 }[m[2]] + (m[3] ? 1 : 0);
        osc.frequency.setValueAtTime(440 * 2 ** ((step - 9) / 12 + (m[5] || head.o || 6) - 4), at);
        out.gain.setValueAtTime(0.06, at);
        out.gain.setValueAtTime(0, at + len * 0.9);
      }
      at += len;
    }
    osc.onended = stop; osc.start(); osc.stop(at);
    test.classList.add('playing'); test.title = 'Stop';
  });
});
