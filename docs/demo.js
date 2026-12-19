// SPDX-License-Identifier: GPL-3.0-only
const figure = document.querySelector('figure');
const controls = figure.querySelector('.controls');
const buttons = controls.querySelectorAll('button');
const caption = figure.querySelector('figcaption');
const title = figure.querySelector('title');
const message = caption.textContent;
const description = title.textContent;
controls.hidden = false;
buttons.forEach((button, index) => {
  button.addEventListener('click', () => {
    figure.classList.toggle('original', index === 0);
    buttons.forEach(b => b.setAttribute('aria-pressed', String(b === button)));
    caption.textContent = index ? message : 'Your map waits for every old chamber.';
    title.textContent = index ? description : 'Your map behind seven old chambers';
  });
});
