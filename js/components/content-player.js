// Lecteur de contenu (audio/vidéo) par glisser-déposer, pour tester les sons
// d'interaction en superposition avec un vrai contenu multimédia (partie B : sons
// d'identité/contenu). Lecture native <audio>/<video>, totalement indépendante du
// moteur Web Audio des sons d'interaction — les deux se superposent naturellement à
// la sortie audio, sans code de mixage particulier.
window.ContentPlayer = (function () {
  function mount(container) {
    renderDropZone(container);
  }

  function renderDropZone(container) {
    container.innerHTML = '';
    container.className = 'content-player';

    const dropZone = document.createElement('div');
    dropZone.className = 'content-drop-zone';
    dropZone.textContent = 'Glissez un fichier audio ou vidéo ici, ou cliquez pour en choisir un';

    const fileInput = document.createElement('input');
    fileInput.type = 'file';
    fileInput.accept = 'audio/*,video/*';
    fileInput.hidden = true;

    dropZone.addEventListener('click', () => fileInput.click());
    dropZone.addEventListener('dragover', (evt) => {
      evt.preventDefault();
      dropZone.classList.add('drag-over');
    });
    dropZone.addEventListener('dragleave', () => dropZone.classList.remove('drag-over'));
    dropZone.addEventListener('drop', (evt) => {
      evt.preventDefault();
      dropZone.classList.remove('drag-over');
      const file = evt.dataTransfer.files[0];
      if (file) loadFile(container, file);
    });
    fileInput.addEventListener('change', () => {
      const file = fileInput.files[0];
      if (file) loadFile(container, file);
    });

    container.appendChild(dropZone);
    container.appendChild(fileInput);

    const examples = window.ContentPlayerExamples || [];
    if (examples.length > 0) {
      const exampleRow = document.createElement('div');
      exampleRow.className = 'content-examples';
      const label = document.createElement('span');
      label.textContent = 'Ou un exemple : ';
      exampleRow.appendChild(label);
      examples.forEach((example) => {
        const exBtn = document.createElement('button');
        exBtn.type = 'button';
        exBtn.textContent = example.label || example.url;
        exBtn.addEventListener('click', () => showPlayer(container, example.url, example.type || 'audio', example.label || example.url));
        exampleRow.appendChild(exBtn);
      });
      container.appendChild(exampleRow);
    }
  }

  function loadFile(container, file) {
    const url = URL.createObjectURL(file);
    const type = file.type.startsWith('video/') ? 'video' : 'audio';
    showPlayer(container, url, type, file.name);
  }

  function showPlayer(container, url, type, label) {
    container.innerHTML = '';
    container.className = 'content-player';

    const media = document.createElement(type === 'video' ? 'video' : 'audio');
    media.src = url;
    media.controls = true;
    media.className = 'content-player-media';
    container.appendChild(media);

    const nameEl = document.createElement('span');
    nameEl.className = 'content-player-filename';
    nameEl.textContent = label;
    container.appendChild(nameEl);

    const resetBtn = document.createElement('button');
    resetBtn.type = 'button';
    resetBtn.className = 'content-player-reset';
    resetBtn.textContent = 'Changer de fichier';
    resetBtn.addEventListener('click', () => renderDropZone(container));
    container.appendChild(resetBtn);
  }

  return { mount };
})();
