// Page générique pour N paires (son de début / son de fin) déclenchées par un même
// bouton à 3 états — contrairement à click-pair.js qui suit un geste physique d'appui/
// relâchement, ici un simple clic fait avancer un petit automate :
//   idle (blanc, "OPEN")  --clic, joue le son de début-->  open (vert, "CLOSE")
//   open (vert, "CLOSE")  --clic, joue le son de fin-->     closing (bleu, désactivé)
//   closing               --le son de fin se termine-->     idle
// Le bouton est désactivé pendant "closing" : on ne peut pas relancer le son de début
// avant que celui de fin ait fini de jouer (ou ait été coupé par "Arrêter tous les
// sons", qui déclenche aussi l'événement de fin de lecture). Même famille de style que
// click-pair.js (.demo-toggle-button), avec un 3e état .idle (fond blanc).
//
// pageConfig.slots doit lister les slots par paires consécutives :
// [début1, fin1, début2, fin2, ...] (ex: OPEN, CLOSE, NEW, END -> 2 boutons).
//
// pageConfig.contentPlayer === true affiche en haut un lecteur de contenu (glisser-
// déposer audio/vidéo, cf. multi-trigger.js) pour tester ces sons en superposition avec
// un contenu réel.
window.PageRenderer.registerTemplate('toggle-pair', function (rootEl, pageConfig, controller) {
  const wrap = document.createElement('div');
  wrap.className = 'template toggle-pair-template';

  if (pageConfig.contentPlayer && window.ContentPlayer) {
    const playerContainer = document.createElement('div');
    wrap.appendChild(playerContainer);
    window.ContentPlayer.mount(playerContainer);
  }

  const columns = document.createElement('div');
  columns.className = 'click-columns';
  wrap.appendChild(columns);

  for (let i = 0; i < pageConfig.slots.length; i += 2) {
    const startSlot = pageConfig.slots[i];
    const endSlot = pageConfig.slots[i + 1];
    if (!endSlot) break; // slot impair laissé sans paire : configuration incomplète, ignoré

    const column = document.createElement('div');
    column.className = 'click-column';

    const label = document.createElement('p');
    label.className = 'template-hint';
    label.textContent = startSlot.label + ' → ' + endSlot.label;
    column.appendChild(label);

    // Texte du bouton = code du slot (ex: "OPEN"/"CLOSE"), pas "ON"/"OFF" : affiche
    // l'action que le prochain clic va déclencher plutôt qu'un état générique.
    const startCode = startSlot.id.toUpperCase();
    const endCode = endSlot.id.toUpperCase();

    const btn = document.createElement('button');
    btn.type = 'button';
    column.appendChild(btn);

    function setState(state) {
      btn.className = 'demo-toggle-button ' + state;
      btn.disabled = state === 'closing';
      btn.textContent = state === 'open' ? endCode : startCode;
    }

    setState('idle');

    btn.addEventListener('click', () => {
      const isOpening = btn.classList.contains('idle');
      const slot = isOpening ? startSlot : endSlot;
      const source = window.AudioEngine.preview(controller.getBufferFn(slot.id)());

      if (isOpening) {
        setState('open');
        return;
      }

      // Fermeture : bouton désactivé (bleu) tant que le son de fin n'a pas fini de
      // jouer. source est undefined si aucun fichier n'est assigné au slot — dans ce
      // cas rien ne joue, donc retour immédiat à idle plutôt qu'une attente infinie.
      if (!source) {
        setState('idle');
        return;
      }
      setState('closing');
      source.addEventListener('ended', () => setState('idle'), { once: true });
    });

    const listsWrap = document.createElement('div');
    listsWrap.className = 'slots-wrap';
    const startContainer = document.createElement('div');
    const endContainer = document.createElement('div');
    listsWrap.appendChild(startContainer);
    listsWrap.appendChild(endContainer);
    column.appendChild(listsWrap);

    columns.appendChild(column);
    controller.mountSlotList(startSlot.id, startContainer);
    controller.mountSlotList(endSlot.id, endContainer);
  }

  rootEl.appendChild(wrap);
});
