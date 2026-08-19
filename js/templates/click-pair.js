// Page "Bouton (CLICK)" : deux façons de tester les sons de clic, chaque bouton
// directement au-dessus de sa (ses) propre(s) liste(s) de sons, pour un alignement clair.
// - Bouton avec relâchement : bouton à 2 états physiques (bleu OFF / vert ON), suit
//   l'appui/relâchement réel de la souris — CLICK-ON à l'appui, CLICK-OFF au relâchement
//   (même si le curseur a quitté le bouton entretemps) — au-dessus des listes CLICK-ON/CLICK-OFF.
// - Bouton simple : un seul son (CLICK-ONOFF) au clic, avec un flash bref comme les
//   autres actions one-shot — au-dessus de la liste CLICK-ONOFF.
window.PageRenderer.registerTemplate('click-pair', function (rootEl, pageConfig, controller) {
  const wrap = document.createElement('div');
  wrap.className = 'template click-pair-template';

  const title = document.createElement('h2');
  title.textContent = pageConfig.title;
  wrap.appendChild(title);

  const onSlot = pageConfig.slots.find((s) => s.id === 'click-on');
  const offSlot = pageConfig.slots.find((s) => s.id === 'click-off');
  const onoffSlot = pageConfig.slots.find((s) => s.id === 'click-onoff');

  const columns = document.createElement('div');
  columns.className = 'click-columns';

  // Colonne 1 : bouton avec relâchement, directement au-dessus de ses deux listes.
  const pairColumn = document.createElement('div');
  pairColumn.className = 'click-column';

  const pairLabel = document.createElement('p');
  pairLabel.className = 'template-hint';
  pairLabel.textContent = 'Bouton avec relâchement (CLICK-ON + CLICK-OFF)';
  pairColumn.appendChild(pairLabel);

  const pairBtn = document.createElement('button');
  pairBtn.type = 'button';
  pairBtn.className = 'demo-toggle-button off';
  pairBtn.textContent = 'OFF';
  window.PressGesture.bind(pairBtn, {
    onPress: () => {
      pairBtn.className = 'demo-toggle-button on';
      pairBtn.textContent = 'ON';
      window.AudioEngine.preview(controller.getBufferFn(onSlot.id)());
    },
    onRelease: () => {
      pairBtn.className = 'demo-toggle-button off';
      pairBtn.textContent = 'OFF';
      window.AudioEngine.preview(controller.getBufferFn(offSlot.id)());
    },
  });
  pairColumn.appendChild(pairBtn);

  const pairLists = document.createElement('div');
  pairLists.className = 'slots-wrap';
  const onContainer = document.createElement('div');
  const offContainer = document.createElement('div');
  pairLists.appendChild(onContainer);
  pairLists.appendChild(offContainer);
  pairColumn.appendChild(pairLists);

  // Colonne 2 : bouton simple, directement au-dessus de sa liste.
  const singleColumn = document.createElement('div');
  singleColumn.className = 'click-column';

  const singleLabel = document.createElement('p');
  singleLabel.className = 'template-hint';
  singleLabel.textContent = 'Bouton simple (CLICK-ONOFF, un seul son)';
  singleColumn.appendChild(singleLabel);

  const singleBtn = document.createElement('button');
  singleBtn.type = 'button';
  singleBtn.className = 'demo-action-button';
  singleBtn.textContent = 'Bouton';
  singleBtn.addEventListener('click', () => {
    window.AudioEngine.preview(controller.getBufferFn(onoffSlot.id)());
    window.UiUtils.flashButton(singleBtn);
  });
  singleColumn.appendChild(singleBtn);

  const singleLists = document.createElement('div');
  singleLists.className = 'slots-wrap';
  const onoffContainer = document.createElement('div');
  singleLists.appendChild(onoffContainer);
  singleColumn.appendChild(singleLists);

  columns.appendChild(pairColumn);
  columns.appendChild(singleColumn);
  wrap.appendChild(columns);

  controller.mountSlotList(onSlot.id, onContainer);
  controller.mountSlotList(offSlot.id, offContainer);
  controller.mountSlotList(onoffSlot.id, onoffContainer);

  rootEl.appendChild(wrap);
});
