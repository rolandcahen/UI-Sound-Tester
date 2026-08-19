// Page générique pour deux sons mutuellement exclusifs déclenchés par un même bouton
// d'action (YES/NO, WIN/FAIL...). Un sélecteur simule quelle issue se produit au
// prochain clic, car un vrai bouton ne choisit pas lui-même son résultat — c'est la
// logique métier qui décide ; ici c'est le testeur qui simule cette logique pour
// pouvoir auditionner les deux sons à volonté et de façon déterministe.
window.PageRenderer.registerTemplate('binary-outcome', function (rootEl, pageConfig, controller) {
  const wrap = document.createElement('div');
  wrap.className = 'template binary-outcome-template';

  const title = document.createElement('h2');
  title.textContent = pageConfig.title;
  wrap.appendChild(title);

  const [positiveSlot, negativeSlot] = pageConfig.slots;

  const controlWrap = document.createElement('div');
  controlWrap.className = 'simulated-outcome';
  const controlLabel = document.createElement('span');
  controlLabel.textContent = 'Résultat simulé au prochain clic : ';
  controlWrap.appendChild(controlLabel);

  let outcome = positiveSlot.id;
  const radioGroupName = 'outcome-' + pageConfig.id;

  [positiveSlot, negativeSlot].forEach((slot) => {
    const label = document.createElement('label');
    label.className = 'radio-label';
    const radio = document.createElement('input');
    radio.type = 'radio';
    radio.name = radioGroupName;
    radio.value = slot.id;
    radio.checked = slot.id === outcome;
    radio.addEventListener('change', () => { outcome = slot.id; });
    label.appendChild(radio);
    label.appendChild(document.createTextNode(slot.label));
    controlWrap.appendChild(label);
  });

  wrap.appendChild(controlWrap);

  const actionBtn = document.createElement('button');
  actionBtn.type = 'button';
  actionBtn.className = 'demo-action-button';
  actionBtn.textContent = "Déclencher l'action";
  wrap.appendChild(actionBtn);

  const feedback = document.createElement('div');
  feedback.className = 'outcome-feedback';
  wrap.appendChild(feedback);

  actionBtn.addEventListener('click', () => {
    const isPositive = outcome === positiveSlot.id;
    const slot = isPositive ? positiveSlot : negativeSlot;
    window.AudioEngine.preview(controller.getBufferFn(slot.id)());
    window.UiUtils.flashButton(actionBtn);
    feedback.textContent = (isPositive ? '✓ ' : '✗ ') + slot.label;
    feedback.className = 'outcome-feedback ' + (isPositive ? 'positive' : 'negative');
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
