(() => {
const q=id=>document.getElementById(id);
const settings=document.querySelector('section.settings'),device=settings.parentElement,rail=document.createElement('nav');rail.className='page-rail';rail.innerHTML='<strong>Pages</strong>';device.insertBefore(rail,device.querySelector('.device-panel'));rail.append(q('pagebar'));
settings.classList.add('refresh');const head=document.createElement('div');head.className='settings-head';head.innerHTML='<h2>Device</h2><div class="hstack"></div>';settings.prepend(head);head.lastChild.append(q('exportEspBtn'),q('uploadViaUsbBtn'));
const fields=document.createElement('div');fields.className='device-fields';const colors=document.createElement('div');colors.className='swatches';fields.append(q('resControl'),q('gridControl'),q('deviceName').parentElement,colors);for(const id of ['bgColor','btnColor','txtColor','strokeColor','shadowColor','ledColor'])colors.append(q(id).parentElement);head.after(fields);q('button-row-wrapper').remove();
let menu;function dismiss(){if(menu){menu.trigger.setAttribute('aria-expanded','false');menu.remove();menu=null}}
function dropdown(select){const wrap=document.createElement('div'),btn=document.createElement('button');wrap.className='selectbox';btn.type='button';btn.className='menu-trigger';btn.setAttribute('aria-haspopup','listbox');btn.setAttribute('aria-expanded','false');btn.setAttribute('aria-label',select.id);select.after(wrap);wrap.append(select,btn);select.hidden=true;select.style.display='none';const sync=()=>btn.textContent=select.selectedOptions[0]?.textContent||'';new MutationObserver(sync).observe(select,{childList:true,subtree:true});select.addEventListener('change',sync);sync();btn.onclick=()=>{const same=menu?.trigger===btn;dismiss();if(same)return;menu=document.createElement('div');menu.className='drop';menu.trigger=btn;menu.setAttribute('role','listbox');btn.setAttribute('aria-expanded','true');document.documentElement.append(menu);for(const o of select.options){const item=document.createElement('button');item.textContent=o.textContent;item.setAttribute('role','option');item.setAttribute('aria-selected',String(o.selected));item.onclick=()=>{select.value=o.value;select.dispatchEvent(new Event('change',{bubbles:true}));sync();dismiss();btn.focus()};menu.append(item)}const r=btn.getBoundingClientRect();menu.style.minWidth=r.width+'px';menu.style.left=r.left+'px';menu.style.top=(r.bottom+menu.offsetHeight+6<innerHeight?r.bottom+4:r.top-menu.offsetHeight-4)+'px';menu.querySelector('[aria-selected=true]')?.focus({preventScroll:true});menu.onkeydown=e=>{const items=[...menu.children],i=items.indexOf(document.activeElement);if(e.key==='Escape'){dismiss();btn.focus()}else if(['ArrowUp','ArrowDown'].includes(e.key)){e.preventDefault();items[(i+(e.key==='ArrowUp'?-1:1)+items.length)%items.length].focus()}}}}
document.addEventListener('pointerdown',e=>{if(menu&&!menu.contains(e.target)&&!menu.trigger.contains(e.target))dismiss()});addEventListener('resize',dismiss);
for (const id of ['resolutionSelect','cols','rows']) dropdown(q(id));
const preview=q('previewImgRaw').parentElement,oldPreview=preview.parentElement,lookup=q('iconPath'),iconField=lookup.parentElement.parentElement,iconLayout=iconField.parentElement;
const previewBox=document.createElement('div');previewBox.className='mini-preview';previewBox.title='Button preview';previewBox.append(preview);oldPreview.remove();iconLayout.prepend(previewBox);iconLayout.classList.add('icon-layout');iconField.classList.add('icon-field');
function refreshIconCaption(){lookup.parentElement.classList.toggle('is-embedded',lookup.value.startsWith('data:'))}
new MutationObserver(refreshIconCaption).observe(q('editor'),{attributes:true,attributeFilter:['open']});lookup.addEventListener('input',refreshIconCaption);lookup.addEventListener('blur',refreshIconCaption);
function positionThemePanel(){const panel=q('themesPanel');if(!panel)return;const r=q('themesBtn').getBoundingClientRect(),scale=panel.getBoundingClientRect().width/panel.offsetWidth||1;panel.classList.add('anchored');panel.style.left=Math.max(8,Math.min(innerWidth-panel.offsetWidth*scale-8,r.right-panel.offsetWidth*scale))/scale+'px';panel.style.top=(r.bottom+6)/scale+'px';panel.style.maxHeight=Math.max(96,(innerHeight-r.bottom-14)/scale)+'px'}
function groupSettings(dialog){
 const editor=dialog.querySelector('.editor'),labels=[...editor.querySelectorAll(':scope > label')],nav=document.createElement('nav'),body=document.createElement('div');nav.className='pref-nav';body.className='pref-body';labels[0].before(nav,body);
 const categories={'General':['startupLabel','windowBehavior','language'],'Device':['sounds','screen'],'Weather':['weatherSettings'],'Developer':['developer'],'About':['about']};
 const pairs=labels.map(label=>{const box=label.nextElementSibling;body.append(label,box);return [label.dataset.i18n.split('.').pop(),label,box]});
 function show(name){for(const [id,label,box] of pairs)label.hidden=box.hidden=!categories[name].includes(id);for(const b of nav.children)b.setAttribute('aria-pressed',String(b.textContent===name));body.scrollTop=0}
 for(const name of Object.keys(categories)){const b=document.createElement('button');b.type='button';b.textContent=name;b.onclick=()=>show(name);nav.append(b)}show('General');
}
new MutationObserver(records=>{for(const record of records)for(const n of record.addedNodes){if(n.id==='themesPanel')positionThemePanel();if(n.id==='appSettingsDialog')groupSettings(n)}}).observe(document.body,{childList:true});
addEventListener('scroll',positionThemePanel,true);addEventListener('resize',positionThemePanel);
const brandTitle=document.querySelector('.main-header h1');
brandTitle.classList.add('brand-lockup');brandTitle.querySelector('img').alt='';brandTitle.append('SmartDeck');
function brandLink(label,url){const link=document.createElement('a');link.textContent=label;link.href=url;link.addEventListener('click',event=>{event.preventDefault();window.electronAPI.shell.openExternal(url)});link.target='_blank';link.rel='noopener noreferrer';return link}
function makeCredit(){
 const credit=document.createElement('small');
 credit.className='brand-credit';
 credit.append('by ',brandLink('oznlab','https://oznlab.com'));
 return credit;
}
const wordmark=document.createElement('span');
wordmark.className='brand-line';
wordmark.append(brandTitle.lastChild,makeCredit());
brandTitle.append(wordmark);
const version=document.querySelector('.app-version-text');
const signature=document.createElement('span');
signature.className='version-line brand-line';
version.before(signature);
signature.append(version,makeCredit());
const oldGroupSettings=groupSettings;groupSettings=function(dialog){const about=dialog.querySelector('[data-i18n="settings.about"]').nextElementSibling;const links=document.createElement('nav');links.className='about-links';links.setAttribute('aria-label','OZNLab');for(const [n,u] of [['oznlab.com','https://oznlab.com'],['GitHub','https://github.com/ozancs'],['YouTube','https://www.youtube.com/@oznlab']])links.append(brandLink(n+' ↗',u));about.prepend(links);oldGroupSettings(dialog)};

})();
