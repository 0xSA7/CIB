var ParseHTML = function(src){
    this.src = src;
    this.buttonCollection = [];
};

/*
* @param {String} attr
* @returns {String} 
*/
ParseHTML.prototype.findAttr =  function (src, attr){
    
    var _src = src || this.src;
    var ret_attr = '';
    if (_src.constructor.name === 'String' && attr.constructor.name === 'String'){
        var _len = _src.length;
        var _attr = ' ' + attr + '="';
        var _start = _src.indexOf(_attr);

        for (var i=_start+_attr.length; i<_len; i++){
          if (_src[i] !== '"'){
            ret_attr += _src[i];
          } else {
            break;
          }
        }
    } 
    return ret_attr;
};

/*
* @param {String} tag
* @returns {Array of String} HTML collection
* 
* * Works for such HTML elemtns: button, HTML comment, table, ul, h1-h6, form
*/
ParseHTML.prototype.findHTMLElement = function(tag){
    var collection = [];
    var _openTag = '<' + tag;
    var _closeTag = '</' + tag + '>';
    var start = 0;
    var end = 0;
    var len = this.src.length;
    var result = '';

    for (var i=0; i<len; i++){
        if(this.src.substring(i, i+_openTag.length) === _openTag){
            start = i;
        } else if (this.src.substring(i, i+_closeTag.length) === _closeTag){
            end = i+_closeTag.length;
            result = this.src.substring(start, end).replace(/(\r\n|\n|\r)/gm," ").replace(/\s+/g," ");
            collection.push(result);
        }
    }
    return collection;
};

/*
* @param {String}
* @returns {Array of Object} HTML collection
*/
ParseHTML.prototype.findButtons = function(){
    var buttons = this.findHTMLElement('button');
    var len = buttons.length;
        
    for (var i=0; i<len; i++){
        var accesskey = this.findAttr(buttons[i], 'accesskey');
        var action = this.findAttr(buttons[i], 'action');
        
        this.buttonCollection.push({
            'accesskey': accesskey,
            'action': action
        });
    }
    return this.buttonCollection;
};
