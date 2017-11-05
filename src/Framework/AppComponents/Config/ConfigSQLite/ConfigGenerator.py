__author__ = 'LionelB1'

DB_NAME = "CONFIG"
TABLE_NAME = "TABLE"
ELT_NAME = "ELEMENT"
ROOT_PATH = "ROOT"
RECORD_NAME = "RECORD"
FIELD_NAME = "FIELD"
FIELD_DEFAULT_VALUE = "DEFAULT_VALUE"
ROWS = "ROWS"

DB_SCHEME_FILENAME = "config_db_schema.xml"
DB_DATA_FILENAME = "config_file_data.xml"
DB_FORMAT_FILENAME = "config_file_format.xml"

INPUT_FILENAME = "EMV.txt"

class XMLIndenter:
    def __init__(self, filename):
        self._f = open(filename,"w")
        self._indent = 0
        self._f.write("""<?xml version="1.0" encoding="UTF-8"?>\n""")

    def inc_indent(self):
        self._indent += 1

    def dec_indent(self):
        if (self._indent>0):
            self._indent -= 1

    def writeln(self,str):
        s = "\t"*self._indent
        self._f.write(s+str+"\n")

    def close(self):
        self._f.close()

class ConfigReader:
    def __init__(self, filename):
        self._filename = filename
        self.all_tables=[]
        self._read_input_file()

    def _read_input_file(self):
        state_create_table = 0
        state_read_table = 1
        state_close_table = 3
        current_state = state_create_table
        f = open(self._filename, 'r')
        table = {}
        for line in f:
            l = line.strip() # remove space
            if (len(l) == 0):
                continue
            print("processing:",l)
            p = l.split()
            if (current_state == state_create_table):
                if (p[0] != "define"):
                    self._exitOnError("define keyword is missing")

                table[TABLE_NAME] = p[1]
                table[ELT_NAME] = p[2]
                table[RECORD_NAME]=p[3]
                table[ROOT_PATH] = p[4]
                table[FIELD_NAME] = []
                table[ROWS] = []
                current_state = state_read_table
                continue

            if (current_state == state_read_table):
                if (p[0] == "data:"): # process a raw
                    r = p[1].split(',')
                    table[ROWS].append(r)
                    continue

                if (p[0] == "end"): # append table to list of table and create a new dictionary
                    self.all_tables.append(table)
                    table = {}
                    current_state = state_create_table
                    continue

                table[FIELD_NAME].append(p)
                continue


def generate_config_file_data(all_tables):
    f = XMLIndenter(DB_DATA_FILENAME)
    f.writeln("<data>")

    f.inc_indent()
    for table in all_tables:
        f.writeln("<"+table[TABLE_NAME]+">")
        all_fields = table[FIELD_NAME]
        all_rows = table[ROWS]

        f.inc_indent()
        for row in all_rows:
            f.writeln("<"+table[RECORD_NAME]+">")
            i = 0 # index for iterating values in a row
            f.inc_indent()
            for field in all_fields:
                f.writeln("<"+field[0]+">"+row[i]+"</"+field[0]+">")
                i += 1

            f.dec_indent()
            f.writeln("</"+table[RECORD_NAME]+">")

        f.dec_indent()
        f.writeln("</"+table[TABLE_NAME]+">\n")
        
        f.writeln("<"+table[TABLE_NAME]+"_DEFINITION/>")
        f.writeln("</table>");

    f.dec_indent()
    f.writeln("</data>\n")
    f.close()

    
def generate_config_file_format(all_tables):
    f = XMLIndenter(DB_FORMAT_FILENAME)
    f.writeln("""<f:format xmlns:f="http://www.verifone.com/adk/information-service/schema/datafile" filter="xmlfile" library_version="0.1.0">\n""");   
    f.inc_indent()
    for table in all_tables:        
        f.writeln("""<record_type name=\""""+table[TABLE_NAME]+"""">""")   # x:path=\""+table[ROOT_PATH]+"/"+table[TABLE_NAME]+"\">")
        f.writeln("""\t<xattr name="path" value=\""""+table[ROOT_PATH]+"/"+table[TABLE_NAME]+"/"+table[RECORD_NAME]+""""/>""")
        all_fields = table[FIELD_NAME]

        f.inc_indent()
        for field in all_fields:
            f.writeln("""<field name=\""""+field[0]+"\" type=\""+field[1]+"\">")
            f.writeln("""\t <xattr name="path" value=\""""+field[0]+"\"/>")
            f.writeln("</field> ");
        f.dec_indent()
        f.writeln("</record_type>\n")

    f.dec_indent()
    f.writeln("</f:format>")
    f.close()


def generate_config_file_schema(all_tables):
    default = "0"
    f = XMLIndenter(DB_SCHEME_FILENAME)    
    f.writeln("""<db:schema xmlns:db="http://www.verifone.com/adk/information-service/schema/db" backend="sqlite" library_version="0.1.0">\n""");
    f.inc_indent()
    for table in all_tables:
        f.writeln("<table name=\""+table[TABLE_NAME]+"""" create="true">""")        
        all_fields = table[FIELD_NAME]

        f.inc_indent()
        for field in all_fields:
            if field[1] == "TEXT":
                default = "NA"
            else:
                default = "0"
                
            if len (field) > 2 and field[2] == "KEY":
                f.writeln("""<column name=\""""+field[0]+"\" type=\""+field[1]+"""" primary_key="true" nullable="false" default=\""""+default+"\"/>")
            else:
                f.writeln("""<column name=\""""+field[0]+"\" type=\""+field[1]+"\" default=\""+default+"\"/>")
        f.dec_indent()
        f.writeln("</table>\n")

    f.dec_indent()
    f.writeln("</db:schema>")
    f.close()


def generate_keys(all_tables):
    f = open("keys.cpp","w")

    for table in all_tables:
        f.write("#define D_SECTION_NAME_"+table[TABLE_NAME]+"\t\""+table[ELT_NAME]+"\"\n")

    f.write ("\n")
    
    for table in all_tables:
        all_fields = table[FIELD_NAME]

        for field in all_fields:
            if field[0] != "ID":
                f.write("#define  D_KEY_NAME_"+field[0]+" \""+field[0]+"\"\n")

        f.write ("\n")

    f.write ("\n")
    
    for table in all_tables:
        f.write("#define D_SECTION_PATH_"+table[TABLE_NAME]+"\tD_DATABASE_"+DB_NAME+" D_KEY_PATH_SEP D_SECTION_NAME_"+table[TABLE_NAME]+"\n")

    f.write ("\n")
    
    for table in all_tables:
        f.write("const char* const "+DB_NAME+"_"+table[TABLE_NAME]+" = D_SECTION_NAME_"+table[TABLE_NAME]+";\n")

    f.write ("\n")
    
    for table in all_tables:
        all_fields = table[FIELD_NAME]

        for field in all_fields:
            f.write("const char* const "+DB_NAME+"_"+table[TABLE_NAME]+"_"+field[0]+" = D_SECTION_PATH_"+table[TABLE_NAME]+" D_KEY_PATH_SEP D_KEY_NAME_"+field[0]+";\n")

        f.write ("\n")

    f.close()


def generate_keys_header(all_tables):
    f = open("keys.h","w")

    for table in all_tables:
        f.write("extern const char* const "+DB_NAME+"_"+table[TABLE_NAME]+";\n")
        
    f.write ("\n")
    
    for table in all_tables:
        all_fields = table[FIELD_NAME]

        for field in all_fields:
            f.write("extern const char* const "+DB_NAME+"_"+table[TABLE_NAME]+"_"+field[0]+";\n")

        f.write ("\n")

    f.write ("\n")

    f.close()


c = ConfigReader(INPUT_FILENAME)
generate_config_file_data(c.all_tables)
generate_config_file_format(c.all_tables)
generate_config_file_schema(c.all_tables)
generate_keys(c.all_tables)
generate_keys_header(c.all_tables)
