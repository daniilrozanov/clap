# Doxygen 1.17's dynamic menus enable mobile navigation but also generate
# alphabetical shortcuts on short member lists without letter headings.
file(GLOB indexes "html/functions*.html" "html/namespacemembers*.html")
foreach(index IN LISTS indexes)
    file(READ "${index}" page)
    if(page MATCHES "href=\"#index_" AND NOT page MATCHES "id=\"index_")
        string(REGEX REPLACE "<div class=\"qindex\">[^\n]*</div>\n" "" page "${page}")
        file(WRITE "${index}" "${page}")
    endif()
endforeach()

# Doxygen 1.17 animates even "immediate" expandNode calls. Initialize unlinked
# groups as open when Doxygen creates them, before the first layout.
file(READ "html/navtree.js" navtree)
set(group_toggle "a.onclick = node.expandToggle.onclick;")
string(REPLACE "${group_toggle}" "${group_toggle}
      getNode(o, node);
      node.getChildrenUL().style.display = 'block';
      node.plus_img.innerHTML = ARROW_DOWN;
      node.expanded = true;" navtree "${navtree}")
file(WRITE "html/navtree.js" "${navtree}")
