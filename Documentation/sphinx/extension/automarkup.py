#!/usr/bin/python3
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Copyright 2026 Jiamu Sun <39@barroit.sh>
#

from docutils import nodes
from re import ASCII, compile as re_compile
from sphinx.util.nodes import make_refnode

patterns = re_compile(
	r'\b(?:(?P<kind>struct|union|enum|typedef)\s+'
	r'(?P<type_name>[a-zA-Z_]\w*)|(?P<func_name>[a-zA-Z_]\w*)\(\))',
	ASCII,
)

def index_symbols(app, env):
	domain = env.get_domain('c')
	objects = domain.get_objects()
	symbols = {}

	for name, _, objtype, docname, anchor, _ in objects:
		symbols[(objtype, name)] = (docname, anchor)

	if symbols != getattr(env, 'automarkup_symbols', None):
		env.automarkup_symbols = symbols

		return env.found_docs

def text_nodes(node):
	node_list = []

	for child in node.children:
		if isinstance(child, nodes.Text):
			node_list.append(child)

		elif isinstance(child, (nodes.emphasis, nodes.strong)):
			children = text_nodes(child)

			node_list.extend(children)

	return node_list

def resolve_symbol(app, docname, symbols, match):
	kind = match['kind']

	if not kind:
		name = match['func_name']
		target = symbols.get(('function', name))

		if not target:
			target = symbols.get(('macro', name))

	else:
		name = match['type_name']

		if kind == 'typedef':
			kind = 'type'

		target = symbols.get((kind, name))

	if target:
		target_docname, anchor = target
		literal = nodes.literal(match[0], match[0])

		return make_refnode(app.builder, docname, target_docname,
				    anchor, literal, name)

	return nodes.literal(match[0], match[0])

def markup_text(app, docname, symbols, node):
	text = node.astext()
	parts = []
	offset = 0

	for match in patterns.finditer(text):
		ref = resolve_symbol(app, docname, symbols, match)

		if ref:
			start = match.start()
			prefix = nodes.Text(text[offset:start])

			parts.append(prefix)
			parts.append(ref)
			offset = match.end()

	if parts:
		suffix = nodes.Text(text[offset:])

		parts.append(suffix)
		node.parent.replace(node, parts)

def markup_symbols(app, doctree, docname):
	symbols = app.env.automarkup_symbols

	for paragraph in doctree.findall(nodes.paragraph):
		node_list = text_nodes(paragraph)

		for node in node_list:
			markup_text(app, docname, symbols, node)

def setup(app):
	app.connect('env-updated', index_symbols)
	app.connect('doctree-resolved', markup_symbols)

	return {
		'parallel_read_safe': True,
		'parallel_write_safe': True,
	}
