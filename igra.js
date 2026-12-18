const prostor = document.querySelector('#igralna-povrsina');
const gumb = document.querySelector('#zacetek');
const stanje = document.querySelector('#stanje-igre');
const pot = prostor.dataset.gameSrc.trim();
let iframe = null;
let casovnik;
function ponovi() {
  clearTimeout(casovnik);
  stanje.textContent = "Igre ni bilo mogoče naložiti. Preveri lokalni strežnik in poskusi znova.";
  iframe?.remove();
  iframe = null;
  gumb.disabled = false;
  gumb.textContent = "Poskusi znova";
}

if (pot && location.protocol !== 'file:') {
  gumb.disabled = false;
  stanje.textContent = 'Klikni Začni za nalaganje igre.';
  gumb.addEventListener('click', () => {
    if (iframe) {
      // Ko je igra že naložena, vrni fokus na igralno površino.
      iframe.contentWindow.focus();
      iframe.contentWindow.postMessage({ type: 'orion-focus' }, location.origin);
      return;
    }
    iframe = document.createElement('iframe');
    iframe.title = 'Interaktivna igra ORION';
    iframe.src = pot;
    iframe.allow = 'autoplay; fullscreen';
    prostor.replaceChildren(iframe);
    stanje.textContent = 'Nalaganje igre …';
    gumb.disabled = true;
    iframe.focus();
    casovnik = setTimeout(ponovi, 30000);
  });
  window.addEventListener('message', (dogodek) => {
    if (!iframe || dogodek.source !== iframe.contentWindow || dogodek.origin !== location.origin) return;
    if (dogodek.data?.type === 'orion-ready') {
      clearTimeout(casovnik);
      stanje.textContent = 'Igra je pripravljena. Klikni igralno površino in pritisni Enter.';
      gumb.disabled = false;
      gumb.textContent = 'Igraj';
    } else if (dogodek.data?.type === 'orion-error') {
      ponovi();
    }
  });
} else {
  stanje.textContent = 'Za zagon igre uporabi lokalni strežnik (zagon.py).';
}
