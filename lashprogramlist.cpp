#include <iostream>

#include <libxml/tree.h>

#include "lashprogramlist.hpp"


LASHProgramList::LASHProgramList(const string& filename) 
  : m_filename(filename) {

  if (m_filename != "") {
    
    xmlDocPtr doc = xmlParseFile(m_filename.c_str());
    if (!doc) {
      cerr<<"Could not parse '"<<m_filename<<"'"<<endl;
      return;
    }
    xmlNodePtr listnode;
    for (listnode = doc->children; listnode; listnode = listnode->next) {
      if (listnode->type == XML_ELEMENT_NODE &&
	  strcmp((const char*)listnode->name, "lash_program_list") == 0)
	break;
    }
    if (!listnode) {
      cerr<<"No program list in "<<m_filename<<endl;
      return;
    }

    for (xmlNodePtr xmlnode = listnode->children; xmlnode; 
	 xmlnode = xmlnode->next) {
      LASHProgram p;
      if (strcmp((const char*)xmlnode->name, "program") == 0) {
	xmlChar *content;
	for (xmlNodePtr propnode = xmlnode->children; propnode; 
	     propnode = propnode->next) {
	  if (!strcmp((const char*)(propnode->name), "name")) {
	    content = xmlNodeGetContent(propnode);
	    p.name = (const char*)content;
	    xmlFree(content);
	  } 
	  else if (!strcmp((const char*)(propnode->name), "dir")) {
	    content = xmlNodeGetContent(propnode);
	    p.dir = (const char*)content;
	    xmlFree(content);
	  } 
	  else if (!strcmp((const char*) propnode->name, "arg")) {
	    content = xmlNodeGetContent(propnode);
	    p.args.push_back((const char*)content);
	    xmlFree(content);
	  }
	}
      }
      
      if (p.name != "" && p.dir != "" && p.args.size() > 0)
	m_programs.push_back(p);
      else
	cerr<<"Failed to parse a program from the program list"<<endl;
    }

  }
}


void LASHProgramList::find_programs(const string& session_dir) {

  string filename = session_dir + "/.lash_info";
  cerr<<"Will try to parse "<<filename<<endl;
  
  /* Big chunk of C code partially stolen from lashd follows */
  /* It is supposed to parse the .lash_info file from the session
     directory and find the programs used. There's no guarantee that
     the .lash_info file is still there, but what the hell... */
  xmlDocPtr doc = xmlParseFile(filename.c_str());
  if (!doc) {
    cerr<<"Could not parse '"<<filename<<"'"<<endl;
    return;
  }
  xmlNodePtr projectnode, xmlnode;
  for (projectnode = doc->children; projectnode;
       projectnode = projectnode->next) {
    if (projectnode->type == XML_ELEMENT_NODE
	&& strcmp((const char*)projectnode->name, "lash_project") == 0)
      break;
  }
  if (!projectnode) {
    cerr<<"No lash_project node in doc"<<endl;
    return;
  }
  
  LASHProgram p;
  for (xmlnode = projectnode->children; xmlnode; xmlnode = xmlnode->next) {
    if (strcmp((const char*)xmlnode->name, "client") == 0) {
      p = LASHProgram();
      xmlNodePtr parent = xmlnode;
      xmlNodePtr xmlnode, argnode;
      xmlChar *content;
      for (xmlnode = parent->children; xmlnode; xmlnode = xmlnode->next) {
	if (!strcmp((const char*)(xmlnode->name), "class")) {
	  content = xmlNodeGetContent(xmlnode);
	  p.name = (const char*)content;
	  cerr<<"found client "<<p.name<<endl;
	  xmlFree(content);
	} else if (!strcmp((const char*)(xmlnode->name), "working_directory")) {
	  content = xmlNodeGetContent(xmlnode);
	  p.dir = (const char*)content;
	  xmlFree(content);
	} else if (!strcmp((const char*)(xmlnode->name), "arg_set")) {
	  for (argnode = xmlnode->children; argnode;
	       argnode = argnode->next) {
	    if (!strcmp((const char*) argnode->name, "arg")) {
	      content = xmlNodeGetContent(argnode);
	      p.args.push_back((const char*)content);
	      xmlFree(content);
	    }
	  }
	}
      }
    }
  }
  
  m_programs.push_back(p);
  
  
  /* That's the reading taken care of, now we want to write all programs to
     our persistent file right away (in case we get killed later). */
  {
    xmlDocPtr doc = xmlNewDoc((const xmlChar*)XML_DEFAULT_VERSION);
    xmlNodePtr lash_program_list = 
      xmlNewDocNode(doc, NULL, (const xmlChar*)"lash_program_list", NULL);
    xmlAddChild((xmlNodePtr) doc, lash_program_list);
    for (size_t i = 0; i < m_programs.size(); ++i) {
      xmlNodePtr programxml = 
	xmlNewChild(lash_program_list, NULL, (const xmlChar*)"program", NULL);
      xmlNewChild(programxml, NULL, (const xmlChar*)"name", 
		  (const xmlChar*)m_programs[i].name.c_str());
      xmlNewChild(programxml, NULL, (const xmlChar*)"dir",
		  (const xmlChar*)m_programs[i].dir.c_str());
      for (size_t j = 0; j < m_programs[i].args.size(); ++j) {
	xmlNewChild(programxml, NULL, (const xmlChar*)"arg",
		    (const xmlChar*)m_programs[i].args[j].c_str());
      }
    }
    cerr<<"Saving program list to file "<<m_filename<<endl;
    int err = xmlSaveFormatFile(m_filename.c_str(), doc, 1);
    if (err == -1)
      cerr<<"Could not save program list to XML file"<<endl;
  }
  
  /* And tell anyone listening that the list has changed */
  signal_list_changed(m_programs);
}


const vector<LASHProgram>& LASHProgramList::get_programs() const {
  return m_programs;
}
