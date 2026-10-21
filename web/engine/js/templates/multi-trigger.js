// Page générique pour N sons indépendants sur une même page, chacun avec son propre
// bouton directement au-dessus de sa liste de variantes — généralisation de
// single-trigger.js à plusieurs slots (ex: OPEN/CLOSE/NEW/END, VIRC/VIRM/VIRL).
// pageConfig.contentPlayer === true affiche en haut un lecteur de contenu (glisser-
// déposer audio/vidéo) pour tester ces sons en superposition avec un contenu réel.
window.PageRenderer.registerTemplate('multi-trigger', function (rootEl, pageConfig, controller) {
  const wrap = document.createElement('div');
  wrap.className = 'template multi-trigger-template';

  if (pageConfig.contentPlayer && window.ContentPlayer) {
    const playerContainer = document.createElement('div');
    wrap.appendChild(playerContainer);
    window.ContentPlayer.mount(playerContainer);
  }

  const columns = document.createElement('div');
  columns.className = 'click-columns';
  wrap.appendChild(columns);

  pageConfig.slots.forEach((slot) => {
    const column = document.createElement('div');
    column.className = 'click-column';

    const btn = document.createElement('button');
    btn.type = 'button';
    btn.className = 'demo-action-button';
    btn.textContent = slot.label;
    column.appendChild(btn);

    window.AudioEngine.bind(btn, slot, controller.getBufferFn(slot.id));
    btn.addEventListener('click', () => window.UiUtils.flashButton(btn));

    const listsWrap = document.createElement('div');
    listsWrap.className = 'slots-wrap';
    const listContainer = document.createElement('div');
    listsWrap.appendChild(listContainer);
    column.appendChild(listsWrap);

    columns.appendChild(column);
    controller.mountSlotList(slot.id, listContainer);
  });

  rootEl.appendChild(wrap);
});
