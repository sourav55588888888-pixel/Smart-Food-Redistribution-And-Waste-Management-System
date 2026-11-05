// Load trusted, bundled HTML before any page binds events or queries its elements.
export async function loadTemplates() {
  const slots = [...document.querySelectorAll('[data-page], [data-component]')];
  await Promise.all(slots.map(async slot => {
    const file = slot.dataset.page ? 'pages/' + slot.dataset.page : 'components/' + slot.dataset.component;
    const response = await fetch(file + '.html');
    if (!response.ok) throw new Error('Unable to load ' + file);
    slot.outerHTML = await response.text();
  }));
}
