// Page générique pour un son autonome à un seul déclencheur (CANCEL, WAIT, PROMPT, ERROR...).
// Réutilise AudioEngine.bind : un seul élément, un seul slot, correspond exactement au
// cas que la table trigger×mode générique du moteur audio est conçue pour couvrir.
// - mode "oneshot" : flash bref du bouton à chaque déclenchement.
// - mode "loop" (ex: WAIT) : le bouton reste "actif" visuellement tant que la boucle tourne.
// - slot.allowModeChoice : affiche un sélecteur one-shot/bouclé (ex: ERROR peut être testé
//   dans les deux modes), le choix est mémorisé et rebranche le bouton en conséquence.
// - pageConfig.icon : pour les événements sans interaction utilisateur (PROMPT, ERROR),
//   bouton icône/emoji sans texte plutôt que le bouton d'action standard.
// - pageConfig.contentPlayer === true affiche en haut un lecteur de contenu (glisser-
//   déposer audio/vidéo, cf. js/templates/multi-trigger.js) pour tester ce son en
//   superposition avec un contenu réel (ex: tapis sonore en fond avec ducking).
window.PageRenderer.registerTemplate('single-trigger', function (rootEl, pageConfig, controller) {
  const wrap = document.createElement('div');
  wrap.className = 'template single-trigger-template';

  if (pageConfig.contentPlayer && window.ContentPlayer) {
    const playerContainer = document.createElement('div');
    wrap.appendChild(playerContainer);
    window.ContentPlayer.mount(playerContainer);
  }

  const slot = pageConfig.slots[0];
  const modeKey = window.StorageKeys.modeKey(pageConfig.id, slot.id);

  function currentMode() {
    if (!slot.allowModeChoice) return slot.mode;
    return localStorage.getItem(modeKey) || slot.mode;
  }

  const hint = document.createElement('p');
  hint.className = 'template-hint';
  hint.textContent = "Clic pour démarrer la boucle, reclic pour l'arrêter.";
  wrap.appendChild(hint);

  const btn = document.createElement('button');
  btn.type = 'button';
  wrap.appendChild(btn);

  function applyMode(mode) {
    hint.hidden = mode !== 'loop';

    if (pageConfig.icon) {
      btn.className = 'icon-button';
      btn.textContent = pageConfig.icon;
      btn.title = pageConfig.title;
      btn.setAttribute('aria-label', pageConfig.title);
    } else {
      btn.className = 'demo-action-button';
      btn.textContent = mode === 'loop' ? 'Démarrer / arrêter' : 'Déclencher';
    }

    window.AudioEngine.bind(btn, Object.assign({}, slot, { mode }), controller.getBufferFn(slot.id), (isActive) => {
      btn.classList.toggle('active', isActive);
    });
  }

  if (slot.allowModeChoice) {
    const modeChoice = document.createElement('div');
    modeChoice.className = 'mode-choice';
    const legend = document.createElement('span');
    legend.textContent = 'Mode : ';
    modeChoice.appendChild(legend);

    [['oneshot', 'One-shot'], ['loop', 'Bouclé']].forEach(([value, text]) => {
      const label = document.createElement('label');
      label.className = 'radio-label';
      const radio = document.createElement('input');
      radio.type = 'radio';
      radio.name = 'mode-' + pageConfig.id + '-' + slot.id;
      radio.value = value;
      radio.checked = currentMode() === value;
      radio.addEventListener('change', () => {
        localStorage.setItem(modeKey, value);
        applyMode(value);
      });
      label.appendChild(radio);
      label.appendChild(document.createTextNode(text));
      modeChoice.appendChild(label);
    });

    wrap.insertBefore(modeChoice, hint);
  }

  // Ajouté une seule fois : AudioEngine.bind()/unbind() (appelé à chaque changement de
  // mode) ne touche pas aux écouteurs posés en dehors de son propre suivi interne.
  btn.addEventListener('click', () => {
    if (currentMode() !== 'loop') window.UiUtils.flashButton(btn);
  });

  applyMode(currentMode());

  const slotsWrap = document.createElement('div');
  slotsWrap.className = 'slots-wrap';
  wrap.appendChild(slotsWrap);

  const container = document.createElement('div');
  slotsWrap.appendChild(container);
  controller.mountSlotList(slot.id, container);

  rootEl.appendChild(wrap);
});
