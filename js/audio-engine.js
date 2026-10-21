// Moteur audio générique : Web Audio API (AudioBufferSourceNode), pas <audio> HTML.
// Une nouvelle source jetable par déclenchement -> pas de glitch sur des clics rapprochés/chevauchants.
window.AudioEngine = (function () {
  let ctx = null;
  const bufferCache = new Map(); // cacheKey -> { lastModified, buffer }
  const boundElements = new WeakMap(); // el -> { listeners: [{type, handler}], state }

  // Registre des sources en cours de lecture, pour stopAll(). Toute source créée par
  // preview()/startLoop()/le bind() interne passe par trackSource(), qui l'enregistre et
  // nettoie automatiquement le registre à la fin naturelle du son ('ended').
  const activeSources = new Set();
  const entryBySource = new WeakMap();

  function getContext() {
    if (!ctx) ctx = new (window.AudioContext || window.webkitAudioContext)();
    return ctx;
  }

  function resumeContext() {
    const c = getContext();
    if (c.state === 'suspended') c.resume();
    return c;
  }

  function trackSource(source, onStop) {
    const entry = { source, onStop, done: false };
    activeSources.add(entry);
    entryBySource.set(source, entry);
    source.onended = () => finishEntry(entry);
    return entry;
  }

  function finishEntry(entry) {
    if (entry.done) return;
    entry.done = true;
    activeSources.delete(entry);
    if (entry.onStop) entry.onStop();
  }

  function stopEntry(entry) {
    if (entry.done) return;
    try { entry.source.stop(); } catch (err) { /* déjà arrêté */ }
    entry.source.disconnect();
    finishEntry(entry);
  }

  // Arrête immédiatement tous les sons en cours (preview, boucles, HOLD...), en
  // redéclenchant proprement les callbacks d'état associés (boutons qui redeviennent
  // visuellement inactifs).
  function stopAll() {
    Array.from(activeSources).forEach(stopEntry);
  }

  // Décode (ou récupère du cache) l'AudioBuffer d'un fichier.
  // cacheKey identifie le fichier (ex: "CLICK/click-on-v1.wav").
  // Redécode automatiquement si fileEntry.lastModified a changé (fichier réexporté du DAW).
  // fileEntry.getFile() abstrait la source (FileSystemFileHandle local ou fetch() distant),
  // pour que ce moteur soit partagé entre l'outil local et la version web.
  async function loadBuffer(cacheKey, fileEntry) {
    const cached = bufferCache.get(cacheKey);
    if (cached && cached.lastModified === fileEntry.lastModified) {
      return cached.buffer;
    }
    const file = await fileEntry.getFile();
    const arrayBuffer = await file.arrayBuffer();
    const buffer = await resumeContext().decodeAudioData(arrayBuffer);
    bufferCache.set(cacheKey, { lastModified: fileEntry.lastModified, buffer });
    return buffer;
  }

  function invalidate(cacheKey) {
    bufferCache.delete(cacheKey);
  }

  // Lecture immédiate et isolée, indépendante de tout binding (utilisée pour la preview).
  function preview(buffer) {
    if (!buffer) return;
    const c = resumeContext();
    const source = c.createBufferSource();
    source.buffer = buffer;
    source.connect(c.destination);
    trackSource(source, null);
    source.start();
    return source;
  }

  // Démarre une boucle et retourne sa source, à arrêter plus tard via stopSource().
  // Pour les templates qui gèrent eux-mêmes un geste composite (ex: HOLD couplé à
  // un son de départ/arrivée distinct), plutôt que le binding trigger×mode générique.
  // onStop, si fourni, est appelé quand la boucle s'arrête (via stopSource(), stopAll(),
  // ou naturellement) — permet au template de réinitialiser son état visuel dans tous les cas.
  function startLoop(buffer, onStop) {
    if (!buffer) return null;
    const c = resumeContext();
    const source = c.createBufferSource();
    source.buffer = buffer;
    source.loop = true;
    source.connect(c.destination);
    trackSource(source, onStop);
    source.start();
    return source;
  }

  function stopSource(source) {
    const entry = entryBySource.get(source);
    if (entry) {
      stopEntry(entry);
      return;
    }
    if (!source) return;
    try { source.stop(); } catch (err) { /* déjà arrêté */ }
    source.disconnect();
  }

  // Attache à `el` le comportement de déclenchement correspondant à slotConfig.trigger/mode.
  // getBufferFn() est appelée à chaque déclenchement pour récupérer le buffer assigné au slot
  // au moment précis du trigger (permet un changement d'assignation en direct).
  // onStateChange(isActive), si fourni, est appelé aux transitions démarrage/arrêt d'une
  // boucle — pour que le template reflète visuellement l'état (ex: bouton WAIT allumé/éteint),
  // y compris quand l'arrêt vient de stopAll() plutôt que d'un reclic.
  function bind(el, slotConfig, getBufferFn, onStateChange) {
    unbind(el);

    const state = { source: null, looping: false };
    const listeners = [];

    function stopActive() {
      if (state.source) stopSource(state.source);
    }

    function startLoop() {
      stopActive();
      const buffer = getBufferFn();
      if (!buffer) return;
      const c = resumeContext();
      const source = c.createBufferSource();
      source.buffer = buffer;
      source.loop = true;
      source.connect(c.destination);
      trackSource(source, () => {
        state.source = null;
        state.looping = false;
        if (onStateChange) onStateChange(false);
      });
      source.start();
      state.source = source;
      state.looping = true;
      if (onStateChange) onStateChange(true);
    }

    function playOneShot() {
      const buffer = getBufferFn();
      preview(buffer);
    }

    function addListener(type, handler) {
      el.addEventListener(type, handler);
      listeners.push({ type, handler });
    }

    const { trigger, mode } = slotConfig;

    if (trigger === 'onclick') {
      if (mode === 'loop') {
        addListener('click', () => (state.looping ? stopActive() : startLoop()));
      } else {
        addListener('click', playOneShot);
      }
    } else if (trigger === 'hover') {
      if (mode === 'loop') {
        addListener('mouseenter', startLoop);
        addListener('mouseleave', stopActive);
      } else {
        addListener('mouseenter', playOneShot);
      }
    } else if (trigger === 'whileclickon') {
      if (mode === 'loop') {
        addListener('mousedown', startLoop);
        addListener('mouseup', stopActive);
        addListener('mouseleave', stopActive); // sécurité: évite un son bloqué si le curseur sort pendant l'appui
      } else {
        addListener('mousedown', playOneShot);
      }
    } else if (trigger === 'onmouseout') {
      if (mode === 'loop') {
        addListener('mouseleave', startLoop);
      } else {
        addListener('mouseleave', playOneShot);
      }
    }

    boundElements.set(el, { listeners, state });
  }

  function unbind(el) {
    const entry = boundElements.get(el);
    if (!entry) return;
    entry.listeners.forEach(({ type, handler }) => el.removeEventListener(type, handler));
    if (entry.state.source) stopSource(entry.state.source);
    boundElements.delete(el);
  }

  return { getContext, resumeContext, loadBuffer, invalidate, preview, startLoop, stopSource, stopAll, bind, unbind };
})();
