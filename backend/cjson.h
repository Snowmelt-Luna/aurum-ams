#ifndef CJSON_H
#define CJSON_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct cJSON {
    struct cJSON *next, *prev, *child;
    int type;
    char *valuestring;
    int valueint;
    double valuedouble;
    char *string;
} cJSON;

/* 类型 */
#define cJSON_Invalid   0
#define cJSON_False     1
#define cJSON_True      2
#define cJSON_NULL      4
#define cJSON_Number    8
#define cJSON_String    16
#define cJSON_Array     32
#define cJSON_Object    64

/* 创建 */
cJSON *cJSON_CreateNull(void);
cJSON *cJSON_CreateTrue(void);
cJSON *cJSON_CreateFalse(void);
cJSON *cJSON_CreateBool(int b);
cJSON *cJSON_CreateNumber(double num);
cJSON *cJSON_CreateString(const char *string);
cJSON *cJSON_CreateArray(void);
cJSON *cJSON_CreateObject(void);

/* 添加 */
cJSON *cJSON_AddItemToArray(cJSON *array, cJSON *item);
cJSON *cJSON_AddItemToObject(cJSON *object, const char *string, cJSON *item);
cJSON *cJSON_DetachItemFromObject(cJSON *object, const char *string);
cJSON *cJSON_ReplaceItemInObject(cJSON *object, const char *string, cJSON *newitem);
cJSON *cJSON_AddNullToObject(cJSON *object, const char *name);
cJSON *cJSON_AddTrueToObject(cJSON *object, const char *name);
cJSON *cJSON_AddFalseToObject(cJSON *object, const char *name);
cJSON *cJSON_AddBoolToObject(cJSON *object, const char *name, int b);
cJSON *cJSON_AddNumberToObject(cJSON *object, const char *name, double n);
cJSON *cJSON_AddStringToObject(cJSON *object, const char *name, const char *s);

/* 查询 */
int    cJSON_GetArraySize(const cJSON *array);
cJSON *cJSON_GetArrayItem(const cJSON *array, int index);
cJSON *cJSON_GetObjectItem(const cJSON *object, const char *string);
cJSON *cJSON_GetObjectItemCaseSensitive(const cJSON *object, const char *string);
cJSON *cJSON_GetErrorPtr(void);

/* 类型判断 */
int cJSON_IsInvalid(const cJSON *item);
int cJSON_IsFalse(const cJSON *item);
int cJSON_IsTrue(const cJSON *item);
int cJSON_IsBool(const cJSON *item);
int cJSON_IsNull(const cJSON *item);
int cJSON_IsNumber(const cJSON *item);
int cJSON_IsString(const cJSON *item);
int cJSON_IsArray(const cJSON *item);
int cJSON_IsObject(const cJSON *item);

/* 取值 */
char       *cJSON_GetStringValue(cJSON *item);
double      cJSON_GetNumberValue(cJSON *item);

/* 解析 / 打印 / 释放 */
cJSON *cJSON_Parse(const char *value);
cJSON *cJSON_ParseWithLength(const char *value, size_t buffer_length);
char   *cJSON_Print(const cJSON *item);
char   *cJSON_PrintUnformatted(const cJSON *item);
void    cJSON_Delete(cJSON *item);
void    cJSON_free(void *ptr);
void   *cJSON_malloc(size_t size);

#ifdef __cplusplus
}
#endif
#endif
