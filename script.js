const observer = new IntersectionObserver((entries) => {
  entries.forEach((entry) => {
    if (entry.isIntersecting) {
      entry.target.classList.add('visible');
      observer.unobserve(entry.target);
    }
  });
}, { threshold: 0.12 });
document.querySelectorAll('.reveal').forEach((element) => observer.observe(element));
const menu = document.querySelector('.menu');
const nav = document.querySelector('#navlinks');
menu.addEventListener('click', () => {
  const open = nav.classList.toggle('open');
  menu.setAttribute('aria-expanded', String(open));
});
nav.querySelectorAll('a').forEach((link) => link.addEventListener('click', () => nav.classList.remove('open')));


// Interactive HERA face: expressions are visual demos, not live hardware controls.
const heraFace = document.querySelector('#heraFace');
const expressionButtons = document.querySelectorAll('.expression-btn');
const speakButton = document.querySelector('#heraSpeak');

expressionButtons.forEach((button) => {
  button.addEventListener('click', () => {
    const expression = button.dataset.expression;
    heraFace.dataset.expression = expression;
    expressionButtons.forEach((item) => {
      const selected = item === button;
      item.classList.toggle('active', selected);
      item.setAttribute('aria-pressed', String(selected));
    });
  });
});

speakButton.addEventListener('click', () => {
  const speaking = heraFace.classList.toggle('speaking');
  speakButton.setAttribute('aria-pressed', String(speaking));
  speakButton.textContent = speaking ? '■ Stop voice animation' : '▶ Try voice animation';
});

// Let HERA gently follow the pointer on devices with a precise pointer.
const facePanel = document.querySelector('.robot-card');
if (window.matchMedia('(pointer: fine)').matches) {
  facePanel.addEventListener('pointermove', (event) => {
    const bounds = facePanel.getBoundingClientRect();
    const x = Math.max(-7, Math.min(7, ((event.clientX - bounds.left) / bounds.width - 0.5) * 14));
    const y = Math.max(-5, Math.min(5, ((event.clientY - bounds.top) / bounds.height - 0.35) * 10));
    heraFace.style.setProperty('--look-x', `${x}px`);
    heraFace.style.setProperty('--look-y', `${y}px`);
  });
  facePanel.addEventListener('pointerleave', () => {
    heraFace.style.setProperty('--look-x', '0px');
    heraFace.style.setProperty('--look-y', '0px');
  });
}
