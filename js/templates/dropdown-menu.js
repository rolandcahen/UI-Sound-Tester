// Page "Menu déroulant (MENU)" : déclencheur + items placeholder.
// Clic sur le déclencheur ouvre (MENU-ON) / ferme (MENU-OFF), clic hors menu ferme
// aussi, survol d'un item déclenche MENU_TICK. Sélectionner un item ferme aussi le
// menu avec MENU-OFF (choisir un item est une des façons de fermer le menu).
window.PageRenderer.registerTemplate('dropdown-menu', function (rootEl, pageConfig, controller) {
  const wrap = document.createElement('div');
  wrap.className = 'template dropdown-menu-template';

  const title = document.createElement('h2');
  title.textContent = pageConfig.title;
  wrap.appendChild(title);

  const menuWrap = document.createElement('div');
  menuWrap.className = 'dropdown-wrap';

  const triggerBtn = document.createElement('button');
  triggerBtn.type = 'button';
  triggerBtn.className = 'dropdown-trigger';
  triggerBtn.textContent = 'Menu ▾';
  menuWrap.appendChild(triggerBtn);

  const listEl = document.createElement('div');
  listEl.className = 'dropdown-list';
  listEl.hidden = true;
  ['Item 1', 'Item 2', 'Item 3'].forEach((label) => {
    const itemEl = document.createElement('div');
    itemEl.className = 'dropdown-item';
    itemEl.textContent = label;
    listEl.appendChild(itemEl);
  });
  menuWrap.appendChild(listEl);
  wrap.appendChild(menuWrap);

  function play(slotId) {
    window.AudioEngine.preview(controller.getBufferFn(slotId)());
  }

  let isOpen = false;

  function handleOutsideClick(evt) {
    if (!menuWrap.contains(evt.target)) closeMenu(true);
  }

  function openMenu() {
    isOpen = true;
    listEl.hidden = false;
    document.addEventListener('click', handleOutsideClick);
    play('menu-on');
  }

  function closeMenu(playCloseSound) {
    isOpen = false;
    listEl.hidden = true;
    document.removeEventListener('click', handleOutsideClick);
    if (playCloseSound) play('menu-off');
  }

  triggerBtn.addEventListener('click', () => (isOpen ? closeMenu(true) : openMenu()));

  Array.from(listEl.children).forEach((itemEl) => {
    itemEl.addEventListener('mouseenter', () => play('menu-tick'));
    itemEl.addEventListener('click', () => closeMenu(true));
  });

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
