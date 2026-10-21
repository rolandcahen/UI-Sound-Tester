// Page "Appui long (HOLD)" : maintenir le clic déclenche CLICK-ON puis démarre la
// boucle HOLD ; relâcher arrête la boucle et joue CLICK-OFF. Le relâchement est détecté
// même si le curseur a quitté le bouton entretemps (ex: on teste en déplaçant la souris
// pendant l'appui) — seul le relâchement du bouton de la souris met fin au son.
// Geste composite propre à cette page : câblé manuellement plutôt que via la table
// trigger×mode générique, qui ne modélise pas "deux sons + une boucle sur un seul bouton".
window.PageRenderer.registerTemplate('hold-button', function (rootEl, pageConfig, controller) {
  const wrap = document.createElement('div');
  wrap.className = 'template hold-button-template';

  const hint = document.createElement('p');
  hint.className = 'template-hint';
  hint.textContent = "Maintenez le clic enfoncé : CLICK-ON au départ, boucle HOLD pendant l'appui, CLICK-OFF au relâchement.";
  wrap.appendChild(hint);

  const btn = document.createElement('button');
  btn.type = 'button';
  btn.className = 'demo-action-button hold-button';
  btn.textContent = 'Maintenir enfoncé';
  wrap.appendChild(btn);

  const holdSlot = pageConfig.slots.find((s) => s.id === 'hold');
  const clickOnSlot = pageConfig.slots.find((s) => s.id === 'click-on');
  const clickOffSlot = pageConfig.slots.find((s) => s.id === 'click-off');

  let activeHoldSource = null;

  // onStop se déclenche que l'arrêt vienne d'un relâchement normal ou de "Arrêter tous
  // les sons" — dans les deux cas CLICK-OFF joue et le bouton redevient visuellement inactif.
  function onHoldStop() {
    activeHoldSource = null;
    window.AudioEngine.preview(controller.getBufferFn(clickOffSlot.id)());
    btn.classList.remove('pressed');
  }

  function startPress() {
    if (activeHoldSource) return;
    window.AudioEngine.preview(controller.getBufferFn(clickOnSlot.id)());
    activeHoldSource = window.AudioEngine.startLoop(controller.getBufferFn(holdSlot.id)(), onHoldStop);
    btn.classList.add('pressed');
  }

  function endPress() {
    if (!activeHoldSource) return;
    window.AudioEngine.stopSource(activeHoldSource);
  }

  window.PressGesture.bind(btn, { onPress: startPress, onRelease: endPress });

  const slotsWrap = document.createElement('div');
  slotsWrap.className = 'slots-wrap';
  wrap.appendChild(slotsWrap);

  pageConfig.slots.forEach((slot) => {
    const container = document.createElement('div');
    slotsWrap.appendChild(container);
    controller.mountSlotList(slot.id, container);
  });

  rootEl.appendChild(wrap);
});
