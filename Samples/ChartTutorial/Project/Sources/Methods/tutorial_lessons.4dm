//%attributes = {}
// The lessons, from Resources/lessons.json: {title; text; steps: [{label; method; interactive}]}.
#DECLARE() : Collection
return JSON Parse(File("/RESOURCES/lessons.json").getText()).lessons
