// Composant générique réutilisé par tous les templates de page :
// pour un slot donné, affiche son dossier de sons (modifiable), la liste des fichiers
// avec preview au clic sur le nom, et assignation via un bouton dédié.
window.SoundSlotList = (function () {
  function render(container, { slot, files, folderName, folderOptions, assignedName, onFolderChange, onPreview, onAssign }) {
    container.innerHTML = '';

    const wrap = document.createElement('div');
    wrap.className = 'sound-slot';

    const heading = document.createElement('h4');
    heading.textContent = slot.label;
    wrap.appendChild(heading);

    const folderRow = document.createElement('div');
    folderRow.className = 'sound-slot-folder';
    const folderLabel = document.createElement('span');
    folderLabel.textContent = 'Dossier : ';
    folderRow.appendChild(folderLabel);

    const folderSelect = document.createElement('select');
    const options = folderOptions && folderOptions.length ? folderOptions : [];
    if (!options.includes(folderName)) {
      const missingOpt = document.createElement('option');
      missingOpt.value = folderName;
      missingOpt.textContent = folderName + (options.length ? ' (introuvable)' : '');
      folderSelect.appendChild(missingOpt);
    }
    options.forEach((name) => {
      const opt = document.createElement('option');
      opt.value = name;
      opt.textContent = name;
      opt.selected = name === folderName;
      folderSelect.appendChild(opt);
    });
    folderSelect.disabled = options.length === 0;
    folderSelect.addEventListener('change', () => onFolderChange(folderSelect.value));
    folderRow.appendChild(folderSelect);
    wrap.appendChild(folderRow);

    if (files.length === 0) {
      const empty = document.createElement('p');
      empty.className = 'sound-slot-empty';
      empty.textContent = `Aucun fichier audio dans "${folderName}".`;
      wrap.appendChild(empty);
      container.appendChild(wrap);
      return;
    }

    const list = document.createElement('ul');
    list.className = 'sound-slot-files';

    files.forEach((fileEntry) => {
      const isAssigned = fileEntry.name === assignedName;
      const li = document.createElement('li');
      li.className = 'sound-slot-file' + (isAssigned ? ' assigned' : '');

      const nameBtn = document.createElement('button');
      nameBtn.type = 'button';
      nameBtn.className = 'sound-slot-file-name';
      nameBtn.textContent = (isAssigned ? '✓ ' : '') + fileEntry.name;
      nameBtn.title = 'Écouter (aperçu, sans changer l\'assignation)';
      nameBtn.addEventListener('click', () => onPreview(fileEntry));

      const assignBtn = document.createElement('button');
      assignBtn.type = 'button';
      assignBtn.className = 'sound-slot-assign';
      assignBtn.textContent = isAssigned ? 'Assigné' : 'Assigner';
      assignBtn.disabled = isAssigned;
      assignBtn.addEventListener('click', () => onAssign(fileEntry));

      li.appendChild(nameBtn);
      li.appendChild(assignBtn);
      list.appendChild(li);
    });

    wrap.appendChild(list);
    container.appendChild(wrap);
  }

  return { render };
})();
