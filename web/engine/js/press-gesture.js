// Geste d'appui/relâchement physique de souris : onPress au mousedown, onRelease au
// mouseup qui suit — même si le curseur a quitté l'élément entretemps (écoute le
// relâchement sur document, comme le ferait un vrai bouton natif), pour tester des
// interactions où l'on maintient le clic puis déplace la souris (ex: HOLD).
window.PressGesture = (function () {
  function bind(el, { onPress, onRelease }) {
    function handleMouseDown() {
      onPress();
      function handleMouseUp() {
        document.removeEventListener('mouseup', handleMouseUp);
        onRelease();
      }
      document.addEventListener('mouseup', handleMouseUp);
    }
    el.addEventListener('mousedown', handleMouseDown);
  }

  return { bind };
})();
