import { readFileSync } from 'node:fs'
import { fileURLToPath } from 'node:url'
import { defineConfig, type DefaultTheme } from 'vitepress'

const sidebarFile = fileURLToPath(new URL('../content/sidebar.md', import.meta.url)).replace(/\\/g, '/')

// the sidebar is the nested list of links in content/sidebar.md
function readSidebar() {
  const root: DefaultTheme.SidebarItem[] = []
  const parents = [{ indent: -1, items: root }]

  for (const line of readFileSync(sidebarFile, 'utf8').split(/\r?\n/)) {
    const match = line.match(/^(\s*)[-*]\s+(?:\[(.+?)\]\((.+?)\)|(.+))$/)
    if (!match) continue

    const indent = match[1].replace(/\t/g, '  ').length
    while (parents[parents.length - 1].indent >= indent) parents.pop()

    // a line without a link is a heading that isn't clickable
    const item: DefaultTheme.SidebarItem = match[2] ? { text: match[2], link: match[3] } : { text: match[4] }
    const siblings = parents[parents.length - 1].items
    siblings.push(item)
    parents.push({ indent, items: (item.items = []) })
  }

  // VitePress styles an entry as a top-level heading only if it has `items`, even empty ones
  const prune = (items: DefaultTheme.SidebarItem[]) => {
    for (const item of items) {
      if (item.items!.length) prune(item.items!)
      else delete item.items
    }
  }
  for (const item of root) prune(item.items!)

  return root
}

export default defineConfig({
  title: 'MaplePad',
  description: 'Documentation for the MaplePad Dreamcast controller emulator',
  // dark only, with no theme switch
  appearance: 'force-dark',
  cleanUrls: true,

  // pages live in content/ and their URLs leave that folder out; the rest of docs/ isn't part of the site
  rewrites: id => id.replace(/^content\//, ''),
  srcExclude: ['content/sidebar.md'],

  vite: {
    server: {
      // image editors lock their temp files while saving
      watch: { ignored: ['**/*.pdnSave', '**/*.tmp', '**/*.TMP'] },
    },
    plugins: [{
      name: 'maplepad-sidebar',
      // treat sidebar.md like part of the config, so saving it reloads the sidebar
      configResolved(config) {
        (config as any).vitepress.configDeps.push(sidebarFile)
      },
    }, {
      name: 'maplepad-locked-files',
      // on Windows, watching a file another program has locked throws EBUSY, which would kill the server
      configureServer(server) {
        server.watcher.on('error', (error: NodeJS.ErrnoException) => {
          if (error.code !== 'EBUSY' && error.code !== 'EPERM') throw error
        })
      },
    }],
  },

  themeConfig: {
    sidebar: readSidebar(),
    outline: [2, 3],
    search: { provider: 'local' },
  },
})
