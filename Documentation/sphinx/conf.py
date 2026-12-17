# SPDX-License-Identifier: GPL-3.0-or-later

from os.path import abspath
from sys import path

def read_version():
	makefile = open('../../Makefile')
	__line = filter(lambda line: 'version := ' in line, makefile)

	line = next(__line)
	cols = line.split()

	return f"v{cols[2]}"

copyright = '2026 Jiamu Sun'
author = 'Jiamu Sun'

project = 'smentlcd'
version = read_version()
release = version

needs_sphinx = '9.1.0'
smartquotes_action = 'q'

html_theme = 'furo'
html_logo = 'images/strawberry.svg'
html_favicon = 'images/strawberry.png'

html_static_path = [
	'style',
]

html_css_files = [
	'dark_mode.css',
	'code_color.css',
	'code_inline.css',
	'code_tab.css',
	'layout.css',
	'table.css',
]

extensions = [
	'automarkup',
	'linuxdoc.cdomain',
	'linuxdoc.rstKernelDoc',
	'sphinx.ext.autosectionlabel',
	'sphinx_copybutton',
	'sphinx_new_tab_link',
	'sphinx_tabs.tabs',
]

kernel_doc_srctree = '..'

autosectionlabel_prefix_document = True
autosectionlabel_maxdepth = 2

new_tab_link_show_external_link_icon = True

sphinx_tabs_disable_css_loading = True
sphinx_tabs_disable_tab_closing = True

ext_dir = abspath('extension')

path.insert(0, ext_dir)
