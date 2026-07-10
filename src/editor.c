#include "editor.h"
#include "ttf.h"

#include <stdlib.h>
#include <string.h>

#define HEADER_SIZE 12U
#define RECORD_SIZE 16U
#define CHECKSUM_MAGIC 0xB1B0AFBAU

typedef struct { uint32_t tag, offset, length; uint8_t *owned; const uint8_t *data; } WorkTable;

static uint16_t u16(const uint8_t *p) { return (uint16_t)(((uint16_t)p[0] << 8U) | p[1]); }
static uint32_t u32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24U) | ((uint32_t)p[1] << 16U) |
           ((uint32_t)p[2] << 8U) | p[3];
}
static void p16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)(v>>8U); p[1]=(uint8_t)v; }
static void p32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)(v>>24U); p[1]=(uint8_t)(v>>16U); p[2]=(uint8_t)(v>>8U); p[3]=(uint8_t)v;
}
static int fits(size_t total, uint32_t off, uint32_t len) {
    return (size_t)off <= total && (size_t)len <= total - (size_t)off;
}
static uint32_t checksum(const uint8_t *data, size_t length) {
    uint32_t sum=0U; size_t pos;
    for (pos=0U; pos<length; pos+=4U) {
        uint32_t word=0U; size_t byte;
        for (byte=0U; byte<4U; ++byte) {
            word <<= 8U; if (pos+byte < length) word |= data[pos+byte];
        }
        sum += word;
    }
    return sum;
}
static WorkTable *find_work(WorkTable *tables, uint16_t count, uint32_t tag) {
    uint16_t index; for(index=0U; index<count; ++index) if(tables[index].tag==tag) return &tables[index];
    return NULL;
}

static uint16_t cmap4_lookup(const uint8_t *sub, size_t length, uint16_t code) {
    uint16_t seg_count, index; size_t end_off, start_off, delta_off, range_off;
    if (length < 16U || u16(sub) != 4U || u16(sub+2U) > length) return 0U;
    seg_count=(uint16_t)(u16(sub+6U)/2U); end_off=14U; start_off=end_off+2U*seg_count+2U;
    delta_off=start_off+2U*seg_count; range_off=delta_off+2U*seg_count;
    if (range_off+2U*seg_count > length) return 0U;
    for(index=0U; index<seg_count; ++index) {
        uint16_t end=u16(sub+end_off+2U*index), start=u16(sub+start_off+2U*index);
        if(code < start || code > end) continue;
        {
            uint16_t delta=u16(sub+delta_off+2U*index), range=u16(sub+range_off+2U*index);
            if(range==0U) return (uint16_t)(code+delta);
            {
                size_t pos=range_off+2U*index+range+2U*(size_t)(code-start);
                uint16_t glyph; if(pos+2U>length) return 0U; glyph=u16(sub+pos);
                return glyph==0U ? 0U : (uint16_t)(glyph+delta);
            }
        }
    }
    return 0U;
}

static EditStatus patch_cmap(WorkTable *table,const EditorMapping *mappings,size_t mapping_count) {
    const uint8_t *source_sub=NULL; size_t source_len=0U,code,groups=0U,index;
    uint16_t *starts,*ends,*deltas; uint16_t count,target; uint8_t *out,*sub; size_t sub_len;
    if(table->length<4U) return EDIT_UNSUPPORTED_CMAP;
    if(mappings==NULL||mapping_count==0U)return EDIT_UNSUPPORTED_CMAP;
    count=u16(table->data+2U);if(4U+8U*(size_t)count>table->length)return EDIT_UNSUPPORTED_CMAP;
    for(index=0U;index<count;++index){uint32_t off=u32(table->data+8U*index+8U);if(off+4U<=table->length&&u16(table->data+off)==4U){source_len=u16(table->data+off+2U);if(fits(table->length,off,(uint32_t)source_len)){source_sub=table->data+off;break;}}}
    if(source_sub==NULL)return EDIT_UNSUPPORTED_CMAP;
    starts=(uint16_t *)malloc(65536U*sizeof(uint16_t));ends=(uint16_t *)malloc(65536U*sizeof(uint16_t));deltas=(uint16_t *)malloc(65536U*sizeof(uint16_t));
    if(starts==NULL||ends==NULL||deltas==NULL){free(starts);free(ends);free(deltas);return EDIT_MEMORY;}
    for(code=0U;code<0xFFFFU;++code){uint16_t glyph=cmap4_lookup(source_sub,source_len,(uint16_t)code),delta;size_t source;
        for(source=0U;source<mapping_count;++source)if(code==mappings[source].source){target=cmap4_lookup(source_sub,source_len,mappings[source].target);if(target==0U){free(starts);free(ends);free(deltas);return EDIT_MISSING_GLYPH;}glyph=target;}
        if(glyph==0U)continue;
        delta=(uint16_t)(glyph-(uint16_t)code);
        if(groups>0U&&ends[groups-1U]+1U==code&&deltas[groups-1U]==delta){ends[groups-1U]=(uint16_t)code;}else{starts[groups]=(uint16_t)code;ends[groups]=(uint16_t)code;deltas[groups]=delta;++groups;}}
    starts[groups]=0xFFFFU;ends[groups]=0xFFFFU;deltas[groups]=1U;++groups;
    if(groups>8190U){free(starts);free(ends);free(deltas);return EDIT_UNSUPPORTED_CMAP;}sub_len=16U+8U*groups;out=(uint8_t *)calloc(20U+sub_len,1U);if(out==NULL){free(starts);free(ends);free(deltas);return EDIT_MEMORY;}
    p16(out,0U);p16(out+2U,2U);p16(out+4U,0U);p16(out+6U,3U);p32(out+8U,20U);p16(out+12U,3U);p16(out+14U,1U);p32(out+16U,20U);sub=out+20U;p16(sub,4U);p16(sub+2U,(uint16_t)sub_len);p16(sub+6U,(uint16_t)(2U*groups));
    {uint16_t power=1U,selector=0U;while((uint16_t)(power*2U)<=groups){power=(uint16_t)(power*2U);++selector;}p16(sub+8U,(uint16_t)(power*2U));p16(sub+10U,selector);p16(sub+12U,(uint16_t)(2U*groups-power*2U));}
    for(index=0U;index<groups;++index){p16(sub+14U+2U*index,ends[index]);p16(sub+16U+2U*groups+2U*index,starts[index]);p16(sub+16U+4U*groups+2U*index,deltas[index]);}
    free(starts);free(ends);free(deltas);table->owned=out;table->data=out;table->length=(uint32_t)(20U+sub_len);return EDIT_OK;
}

static size_t replacement(uint16_t platform,uint16_t name_id,uint8_t *out) {
    const char *text=NULL; size_t index,length;
    if(name_id==1U||name_id==4U||name_id==16U) text="TH Sarabun Prank";
    else if(name_id==6U) text="THSarabunPrank"; else return 0U;
    length=strlen(text);
    if(platform==0U||platform==3U){for(index=0U;index<length;++index){out[2U*index]=0U;out[2U*index+1U]=(uint8_t)text[index];}return 2U*length;}
    if(platform==1U){memcpy(out,text,length);return length;} return 0U;
}

static EditStatus rebuild_name(WorkTable *table) {
    uint16_t count,string_off,index; size_t capacity,total; uint8_t *out;
    if(table->length<6U||u16(table->data)!=0U) return EDIT_UNSUPPORTED_NAME;
    count=u16(table->data+2U); string_off=u16(table->data+4U);
    if(6U+12U*(size_t)count>table->length||string_off>table->length) return EDIT_UNSUPPORTED_NAME;
    capacity=6U+12U*(size_t)count+table->length+128U*(size_t)count;
    out=(uint8_t *)calloc(capacity,1U); if(out==NULL)return EDIT_MEMORY;
    p16(out,0U);p16(out+2U,count);p16(out+4U,(uint16_t)(6U+12U*(size_t)count));total=6U+12U*(size_t)count;
    for(index=0U;index<count;++index){
        const uint8_t *old=table->data+6U+12U*index; uint8_t *record=out+6U+12U*index;
        uint16_t old_len=u16(old+8U),old_off=u16(old+10U),name_id=u16(old+6U); size_t new_len;
        memcpy(record,old,8U); new_len=replacement(u16(old),name_id,out+total);
        if(new_len==0U){if((size_t)string_off+old_off+old_len>table->length){free(out);return EDIT_UNSUPPORTED_NAME;}
            memcpy(out+total,table->data+string_off+old_off,old_len);new_len=old_len;}
        if(new_len>65535U||total-(6U+12U*(size_t)count)>65535U){free(out);return EDIT_UNSUPPORTED_NAME;}
        p16(record+8U,(uint16_t)new_len);p16(record+10U,(uint16_t)(total-(6U+12U*(size_t)count)));total+=new_len;
    }
    table->owned=out;table->data=out;table->length=(uint32_t)total;return EDIT_OK;
}

static void free_tables(WorkTable *tables,uint16_t count){uint16_t i;for(i=0U;i<count;++i)free(tables[i].owned);free(tables);}

EditStatus editor_build_custom(const uint8_t *input,size_t input_length,const EditorMapping *mappings,size_t mapping_count,uint8_t **output,size_t *output_length) {
    TtfFont font; WorkTable *tables,*cmap,*name,*head; uint16_t count,index,original_index; size_t total; uint8_t *built; EditStatus status;
    if(input==NULL||output==NULL||output_length==NULL||ttf_parse(input,input_length,&font)!=TTF_OK)return EDIT_BAD_FONT;
    tables=(WorkTable *)calloc(font.table_count,sizeof(*tables));if(tables==NULL)return EDIT_MEMORY;count=0U;
    for(original_index=0U;original_index<font.table_count;++original_index){const uint8_t *r=input+HEADER_SIZE+RECORD_SIZE*(size_t)original_index;uint32_t tag=u32(r);
        if(tag==ttf_tag('D','S','I','G'))continue;
        tables[count].tag=tag;tables[count].offset=u32(r+8U);tables[count].length=u32(r+12U);
        if(!fits(input_length,tables[count].offset,tables[count].length)){free_tables(tables,count);return EDIT_BAD_FONT;}
        tables[count].data=input+tables[count].offset;++count;}
    cmap=find_work(tables,count,ttf_tag('c','m','a','p'));name=find_work(tables,count,ttf_tag('n','a','m','e'));head=find_work(tables,count,ttf_tag('h','e','a','d'));
    if(cmap==NULL||name==NULL||head==NULL||head->length<12U){free_tables(tables,count);return EDIT_BAD_FONT;}
    status=patch_cmap(cmap,mappings,mapping_count);if(status==EDIT_OK)status=rebuild_name(name);if(status!=EDIT_OK){free_tables(tables,count);return status;}
    head->owned=(uint8_t *)malloc(head->length);if(head->owned==NULL){free_tables(tables,count);return EDIT_MEMORY;}memcpy(head->owned,head->data,head->length);head->data=head->owned;p32(head->owned+8U,0U);
    total=HEADER_SIZE+RECORD_SIZE*(size_t)count;for(index=0U;index<count;++index)total=((total+3U)&~3U)+tables[index].length;
    built=(uint8_t *)calloc(total,1U);if(built==NULL){free_tables(tables,count);return EDIT_MEMORY;}memcpy(built,input,HEADER_SIZE);p16(built+4U,count);
    {uint16_t power=1U,selector=0U;while((uint16_t)(power*2U)<=count){power=(uint16_t)(power*2U);++selector;}p16(built+6U,(uint16_t)(power*16U));p16(built+8U,selector);p16(built+10U,(uint16_t)(count*16U-power*16U));}
    total=HEADER_SIZE+RECORD_SIZE*(size_t)count;
    for(index=0U;index<count;++index){uint8_t *r=built+HEADER_SIZE+RECORD_SIZE*(size_t)index;total=(total+3U)&~3U;tables[index].offset=(uint32_t)total;memcpy(built+total,tables[index].data,tables[index].length);
        p32(r,tables[index].tag);p32(r+4U,checksum(tables[index].data,tables[index].length));p32(r+8U,(uint32_t)total);p32(r+12U,tables[index].length);total+=tables[index].length;}
    p32(built+head->offset+8U,CHECKSUM_MAGIC-checksum(built,total));*output=built;*output_length=total;free_tables(tables,count);return EDIT_OK;
}

EditStatus editor_build_prank(const uint8_t *input,size_t input_length,uint8_t **output,size_t *output_length) {
    static const EditorMapping defaults[]={{0x0E01U,0x0E04U},{0x0E02U,0x0E04U},{0x0E07U,0x0E04U},{0x0E2AU,0x0E04U}};
    return editor_build_custom(input,input_length,defaults,sizeof(defaults)/sizeof(defaults[0]),output,output_length);
}

EditStatus editor_list_cmap(const uint8_t *input,size_t input_length,CmapEntry *entries,size_t capacity,size_t *entry_count) {
    TtfFont font;TtfTable cmap;const uint8_t *sub=NULL;size_t sub_length=0U,code,count=0U;uint16_t records,index;
    if(input==NULL||entry_count==NULL||ttf_parse(input,input_length,&font)!=TTF_OK||ttf_find_table(&font,ttf_tag('c','m','a','p'),&cmap)!=TTF_OK)return EDIT_BAD_FONT;
    records=u16(input+cmap.offset+2U);if(cmap.length<4U||4U+8U*(size_t)records>cmap.length)return EDIT_UNSUPPORTED_CMAP;
    for(index=0U;index<records;++index){uint32_t off=u32(input+cmap.offset+8U+8U*index);if(off+4U<=cmap.length&&u16(input+cmap.offset+off)==4U){sub_length=u16(input+cmap.offset+off+2U);if(fits(cmap.length,off,(uint32_t)sub_length)){sub=input+cmap.offset+off;break;}}}
    if(sub==NULL)return EDIT_UNSUPPORTED_CMAP;
    for(code=0U;code<0xFFFFU;++code){uint16_t glyph=cmap4_lookup(sub,sub_length,(uint16_t)code);if(glyph!=0U){if(entries!=NULL&&count<capacity){entries[count].codepoint=(uint16_t)code;entries[count].glyph_id=glyph;}++count;}}
    *entry_count=count;return EDIT_OK;
}

const char *editor_status_message(EditStatus status){static const char *m[]={"success","invalid font","unsupported cmap layout","unsupported name table","Thai target glyph not found","out of memory","file I/O error","input and output paths are identical"};return (unsigned)status<sizeof(m)/sizeof(m[0])?m[status]:"unknown error";}
