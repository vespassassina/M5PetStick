// His film plays only when asked.
document.querySelectorAll('[data-film]').forEach(button => button.addEventListener('click', () => {
  const on = button.getAttribute('aria-pressed') !== 'true';
  button.setAttribute('aria-pressed', on);
  button.textContent = on ? '❚❚ Pause' : '▶ Play';
  button.previousElementSibling.classList.toggle('playing', on);
}));
