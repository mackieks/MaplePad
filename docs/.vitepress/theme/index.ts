import DefaultTheme from 'vitepress/theme'
import { inBrowser } from 'vitepress'
import type { Theme } from 'vitepress'
import { onMounted } from 'vue'
import AnalogTable from './AnalogTable.vue'
import CableTable from './CableTable.vue'
import CompatTable from './CompatTable.vue'
import InputTable from './InputTable.vue'
import MicTable from './MicTable.vue'
import OledTable from './OledTable.vue'
import PageTable from './PageTable.vue'
import PinTable from './PinTable.vue'
import Pinouts from './Pinouts.vue'
import RtcTable from './RtcTable.vue'
import RumbleTable from './RumbleTable.vue'
import TurboTable from './TurboTable.vue'
import './custom.css'

// a link or URL pointing at a heading inside a collapsed Device Identity section opens that section,
// so the heading has a position to scroll to
function revealHash(scroll: boolean) {
  const id = decodeURIComponent(location.hash.slice(1))
  const target = id ? document.getElementById(id) : null
  let opened = false

  for (let element = target?.parentElement; element; element = element.parentElement) {
    if (element instanceof HTMLDetailsElement && !element.open) {
      element.open = true
      opened = true
    }
  }

  if (opened && scroll) {
    target?.scrollIntoView()
  }
}

// widths proportional to aspect ratios give every image in an .image-row the same height
function sizeRowImage(image: EventTarget | null) {
  if (image instanceof HTMLImageElement && image.naturalHeight && image.closest('.image-row')) {
    image.style.flexGrow = String(image.naturalWidth / image.naturalHeight)
  }
}

function sizeImageRows() {
  document.querySelectorAll('.image-row img').forEach(sizeRowImage)
}

export default {
  extends: DefaultTheme,
  enhanceApp({ app, router }) {
    app.component('AnalogTable', AnalogTable)
    app.component('CableTable', CableTable)
    app.component('CompatTable', CompatTable)
    app.component('InputTable', InputTable)
    app.component('MicTable', MicTable)
    app.component('OledTable', OledTable)
    app.component('PageTable', PageTable)
    app.component('PinTable', PinTable)
    app.component('Pinouts', Pinouts)
    app.component('RtcTable', RtcTable)
    app.component('RumbleTable', RumbleTable)
    app.component('TurboTable', TurboTable)

    if (!inBrowser) {
      return
    }

    // VitePress fires hashchange before it scrolls to a heading on the same page
    window.addEventListener('hashchange', () => revealHash(false))
    document.addEventListener('load', (event) => sizeRowImage(event.target), true)
    router.onAfterRouteChange = () =>
      setTimeout(() => {
        sizeImageRows()
        revealHash(true)
      }, 0)
  },
  setup() {
    onMounted(() => {
      sizeImageRows()
      revealHash(true)
    })
  },
} satisfies Theme
