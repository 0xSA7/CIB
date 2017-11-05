var VFI_UT = function(folderName, deviceFuncKey){
    this.folderName = folderName;
    this.folderPath = '../' + this.folderName;
    
    /*
     * @param {String} fileUrl
     * @returns {data|String}
     */
    this.getFile = function(fileUrl){
        var result = '';

        $.ajax({
            url: fileUrl,
            async: false,
            success: function (data, textStatus, jqXHR) {
                result = data;
            }
        });

        return result;
    };
    
    /*
     * @param {String} filename
     * @param {String} value
     * @returns {Boolean}
     */
    this.parseVariable = function(filename, value){
        var op = '\\<\\?var';
        var cp = '\\?\\>';
        if((filename.search(op + ' ' + value + cp) !== -1) || (filename.search(op + ' ' + value + ' ' + cp) !== -1)){
            return true;
        } else {
            return false;
        }
    };
    
    /*
     * @param {String} filename
     * @param {String} value
     * @returns {Boolean}
     */
    this.parseValue = function(filename, value){
        if(filename.search(value) !== -1){
            return true;
        } else {
            return false;
        }
    };
    
    this.testPagination = function(viewFile){
        ok(this.parseVariable(viewFile, 'bttn_prev_page_enability') === true, '<?var bttn_prev_page_enability?> should be present');
        ok(this.parseValue(viewFile, 'accesskey="'+ deviceFuncKey.Star +'"') === true, 'accesskey="'+ deviceFuncKey.Star +'" for "Up" functionality should be present');
        ok(this.parseVariable(viewFile, 'bttn_up_retcode') === true, '<?var bttn_up_retcode?> should be present');

        ok(this.parseVariable(viewFile, 'bttn_next_page_enability') === true, '<?var bttn_next_page_enability?> should be present');
        ok(this.parseValue(viewFile, 'accesskey="'+ deviceFuncKey.Hash +'"') === true, 'accesskey="'+ deviceFuncKey.Hash +'" for "Down" functionality should be present');
        ok(this.parseVariable(viewFile, 'bttn_down_retcode') === true, '<?var bttn_down_retcode?> should be present');
    };
    
    this.testNegativePositiveBttn = function(viewFile){
        ok(this.parseVariable(viewFile, 'negative_or_positive') === true, '<?var negative_or_positive?> should be present');
        ok(this.parseVariable(viewFile, 'access_bttn_key') === true, '<?var access_bttn_key?> should be present');
        ok(this.parseVariable(viewFile, 'bttn_negative_or_positive_retcode') === true, '<?var bttn_negative_or_positive_retcode?> should be present');
    };
    
    this.testClearBttn = function(viewFile){
        ok(this.parseVariable(viewFile, 'bttn_clear_retcode') === true, '<?var bttn_clear_retcode?> for "Clear" functionality should be present');
        ok(this.parseValue(viewFile, 'accesskey="\\&\\#8;"') === true, 'accesskey="&#8;" for hidden "Clear" functionality should be present');
    };
    
    this.testHiddenCancelBttn = function(viewFile){
        ok(this.parseVariable(viewFile, 'bttn_cancel_retcode') === true, '<?var bttn_cancel_retcode?> for hidden "Cancel" functionality should be present');
        ok(this.parseValue(viewFile, 'accesskey="\\&\\#27;"') === true, 'accesskey="&#27;" for hidden "Cancel" functionality should be present');
    };
        
    this.testHiddenEnterBttn = function(viewFile){
        ok(this.parseVariable(viewFile, 'bttn_enter_retcode') === true, '<?var bttn_enter_retcode?> for hidden "Enter" functionality should be present');
        ok(this.parseValue(viewFile, 'accesskey="\\&\\#13;"') === true, 'accesskey="&#13;" for hidden "Enter" functionality should be present');
    };
    
    this.testIcon = function(viewFile){
        ok(this.parseVariable(viewFile, 'img_path') === true, '<?var img_path?> should be present');
        ok(this.parseVariable(viewFile, 'icon_title') === true, '<?var icon_title?> should be present');
    };
    
    this.testHeader = function(viewFile){
        ok(this.parseVariable(viewFile, 'header_title') === true, '<?var header_title?> should be present');
    };
    
    this.testHeaderWBodyHeader = function(viewFile){
        ok(this.parseVariable(viewFile, 'header_title') === true, '<?var header_title?> should be present');
        ok(this.parseVariable(viewFile, 'body_header') === true, '<?var body_header?> should be present');
    };
    
    this.testHeaderWBodyHeaderMessage = function(viewFile){
        ok(this.parseVariable(viewFile, 'header_title') === true, '<?var header_title?> should be present');
        ok(this.parseVariable(viewFile, 'body_header') === true, '<?var body_header?> should be present');
        ok(this.parseVariable(viewFile, 'body_message') === true, '<?var body_message?> should be present');
    };
    
    this.testBodyHeaderMessage = function(viewFile){
        ok(this.parseVariable(viewFile, 'body_header') === true, '<?var body_header?> should be present');
        ok(this.parseVariable(viewFile, 'body_message') === true, '<?var body_message?> should be present');
    };
    
    this.testNegativeButton = function(viewFile){
        ok(this.parseVariable(viewFile, 'bttn_negative_retcode') === true, '<?var bttn_negative_retcode?> should be present');
        //ok(this.parseVariable(viewFile, 'bttn_negative') === true, '<?var bttn_negative ?> should be present'); //sometime instead of text we have just negative icon
        ok(this.parseValue(viewFile, 'accesskey="\\&\\#27;"') === true, 'accesskey="&#27;" should be present');
    };
    
    this.testNOCancelBttn = function(viewFile){
        ok(this.parseVariable(viewFile, 'bttn_cancel_retcode') === false, '<?var bttn_cancel_retcode?> for "Cancel" functionality should NOT be present');
        ok(this.parseValue(viewFile, 'accesskey="\\&\\#27;"') === false, 'accesskey="&#27;" for "Cancel" functionality should NOT be present');
    };
    
    this.testPositiveButton = function(viewFile){
        ok(this.parseVariable(viewFile, 'bttn_positive_retcode') === true, '<?var bttn_positive_retcode?> should be present');
        //ok(this.parseVariable(viewFile, 'bttn_positive') === true, '<?var bttn_positive ?> should be present'); //sometime instead of text we have just positive icon
        ok(this.parseValue(viewFile, 'accesskey="\\&\\#13;"') === true, 'accesskey="&#13;" should be present');
    };
    
    this.testNOPositiveButton = function(viewFile){
        ok(this.parseVariable(viewFile, 'bttn_positive_retcode') === false, '<?var bttn_positive_retcode?> should NOT be present');
        //ok(this.parseVariable(viewFile, 'bttn_positive') === true, '<?var bttn_positive ?> should be present'); //sometime instead of text we have just positive icon
        ok(this.parseValue(viewFile, 'accesskey="\\&\\#13;"') === false, 'accesskey="&#13;" should NOT be present');
    };
    
    this.testRegularInput = function(viewFile){
        ok(this.parseVariable(viewFile, 'input_type') === true, '<?var input_type?> should be present');
        ok(this.parseVariable(viewFile, 'input_name') === true, '<?var input_name?> should be present');
        ok(this.parseVariable(viewFile, 'input_size') === true, '<?var input_size?> should be present');
        ok(this.parseVariable(viewFile, 'input_maxlength') === true, '<?var input_maxlength?> should be present');
        ok(this.parseVariable(viewFile, 'input_allowed_chars') === true, '<?var input_allowed_chars?> should be present');
        ok(this.parseVariable(viewFile, 'input_precision') === true, '<?var input_precision?> should be present');
        ok(this.parseVariable(viewFile, 'input_mask') === true, '<?var input_mask?> should be present');
        ok(this.parseVariable(viewFile, 'input_placeholder') === true, '<?var input_placeholder?> should be present');
        ok(this.parseVariable(viewFile, 'input_retcode') === true, '<?var input_retcode?> should be present');
        ok(this.parseVariable(viewFile, 'input_value') === true, '<?var input_value?> should be present');
        ok(this.parseVariable(viewFile, 'input_prefix') === true, '<?var input_prefix?> should be present');
    };
    
};

VFI_UT.prototype.runAllTests = function(){
    this.runAboutView();
    this.runAlertImageView();
    this.runAlertMessageView();
    this.runAlertView();
    this.runAlertYesNoView();
    this.runButtonListView();
    this.runGridView();
    this.runGridYesNoView();
    this.runIdleView();
    this.runImageView();
    this.runPasswordView();
    this.runPinInputView();
    this.runPresentCardView();
    this.runProgressView();
    this.runScrollGridClickableListView();
    this.runScrollGridView();
    this.runScrollGridViewEx();
    this.runScrollGridYesNoView();
    this.runScrollListView();
    this.runTextInputGridView();
    this.runTextInputView();
    this.runSearchView();
    this.runSearchResultView();
    this.runSplashView();
    this.runScreenSaverView();
};

VFI_UT.prototype.runAboutView = function(){
    var that = this;
    var file = 'AboutView';
    return QUnit.test( file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        /*
         
        //functionality for buttons. need to wait for Matthias responce about buttons dublicats
        var test = new ParseHTML(viewFile);
        
        var commentCollection = test.findButtons();
        console.log('all buttons', commentCollection);
        
        var testID = arguments[0].test.testId;
        var testContainer = '#qunit-test-output-' + testID;
        */
        
        that.testHeaderWBodyHeader(viewFile);
        ok(that.parseValue(viewFile, '\\<\\?foreach about_array') === true, 'Key-value list whould be represented as "about_array"');
        that.testPagination(viewFile);
        that.testHiddenCancelBttn(viewFile);
        
        
    });
};

VFI_UT.prototype.runAlertImageView = function(){
    var that = this;
    var file = 'AlertImageView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/' + file +'/'+ file +'.html';
        var viewFile = that.getFile(view);

        that.testHeaderWBodyHeader(viewFile);
        ok(that.parseValue(viewFile, '\\<\\?foreach image_value_items') === true, 'Key-value list whould be represented as "image_value_items"');
        that.testNegativePositiveBttn(viewFile);
        that.testNOCancelBttn(viewFile); //the only one action should pe on this screen
    });
};

VFI_UT.prototype.runAlertMessageView = function(){
    var that = this;
    var file = 'AlertMessageView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);

        that.testHeaderWBodyHeaderMessage(viewFile);
        that.testIcon(viewFile);      
        that.testNegativePositiveBttn(viewFile);
        that.testNOCancelBttn(viewFile); //the only one action should pe on this screen
    });
};

VFI_UT.prototype.runAlertView = function(){
    var that = this;
    var file = 'AlertView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);

        that.testHeaderWBodyHeaderMessage(viewFile);
        that.testIcon(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runAlertYesNoView = function(){
    var that = this;
    var file = 'AlertYesNoView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);

        that.testHeaderWBodyHeaderMessage(viewFile);
        that.testIcon(viewFile); 
        that.testNegativeButton(viewFile);
        that.testPositiveButton(viewFile);
        //that.testHiddenCancelBttn(viewFile); can be skipped because we have "cancel" option in negative button
    });
};

VFI_UT.prototype.runButtonListView = function(){
    var that = this;
    var file = 'ButtonListView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseValue(viewFile, '\\<\\?foreach select_items') === true, 'Key-value list whould be represented as "select_items"');
        that.testHeaderWBodyHeaderMessage(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runGridView = function(){
    var that = this;
    var file = 'GridView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseValue(viewFile, '\\<\\?foreach key_value_items') === true, 'Key-value list whould be represented as "key_value_items"');
        that.testHeaderWBodyHeader(viewFile);
        that.testNegativePositiveBttn(viewFile);
        that.testNOCancelBttn(viewFile); //the only one action should pe on this screen
    });
};

VFI_UT.prototype.runGridYesNoView = function(){
    var that = this;
    var file = 'GridYesNoView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseValue(viewFile, '\\<\\?foreach key_value_items') === true, 'Key-value list whould be represented as "key_value_items"');
        that.testHeaderWBodyHeader(viewFile);
        that.testNegativeButton(viewFile);
        that.testPositiveButton(viewFile);
        //that.testHiddenCancelBttn(viewFile); can be skipped because we have "cancel" option in negative button
    });
};

VFI_UT.prototype.runIdleView = function(){
    var that = this;
    var file = 'IdleView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'bttn_dots_retcode') === true, '<?var bttn_dots_retcode?> should be present');
        ok(that.parseVariable(viewFile, 'img_path') === true, '<?var img_path?> should be present');
        that.testBodyHeaderMessage(viewFile);
        that.testRegularInput(viewFile);
        that.testNegativeButton(viewFile);
        that.testPositiveButton(viewFile);
        //that.testHiddenCancelBttn(viewFile); can be skipped because we have "cancel" option in negative button
    });
};

VFI_UT.prototype.runImageView = function(){
    var that = this;
    var file = 'ImageView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'img_path') === true, '<?var img_path?> should be present');
        ok(that.parseVariable(viewFile, 'image_name') === true, '<?var image_name?> should be present');
        that.testHeaderWBodyHeaderMessage(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runPasswordView = function(){
    var that = this;
    var file = 'PasswordView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'img_path') === true, '<?var img_path?> should be present');
        that.testHeaderWBodyHeader(viewFile);
        that.testRegularInput(viewFile);
        that.testNegativeButton(viewFile);
        that.testPositiveButton(viewFile);
        //that.testHiddenCancelBttn(viewFile); can be skipped because we have "cancel" option in negative button
    });
};

VFI_UT.prototype.runPinInputView = function(){
    var that = this;
    var file = 'PinInputView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'extra') === true, '<?var extra?> should be present');
        ok(that.parseVariable(viewFile, 'msgPIN') === true, '<?var msgPIN?> should be present');
        ok(that.parseVariable(viewFile, 'extra2') === true, '<?var extra2?> should be present');
        ok(that.parseVariable(viewFile, 'minPinLen') === true, '<?var minPinLen?> should be present');
        ok(that.parseVariable(viewFile, 'maxPinLen') === true, '<?var maxPinLen?> should be present');
    });
};

VFI_UT.prototype.runPresentCardView = function(){
    var that = this;
    var file = 'PresentCardView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        that.testHeaderWBodyHeaderMessage(viewFile);
        //ok(that.parseVariable(viewFile, 'ctls_enability') === true, '<?var ctls_enability?> should be present'); depends on device
        ok(that.parseValue(viewFile, '\\<\\?foreach select_card_technology') === true, 'Key-value list whould be represented as "key_value_items"');
        that.testHiddenCancelBttn(viewFile);
        that.testHiddenEnterBttn(viewFile);
    });
};

VFI_UT.prototype.runProgressView = function(){
    var that = this;
    var file = 'ProgressView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'img_path') === true, '<?var img_path?> should be present');
        that.testHeaderWBodyHeaderMessage(viewFile);
        ok(that.parseValue(viewFile, '\\<\\?foreach progress_items') === true, 'Key-value list whould be represented as "progress_items"');
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runScrollGridClickableListView = function(){
    var that = this;
    var file = 'ScrollGridClickableListView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'header_title') === true, '<?var header_title?> should be present');
        ok(that.parseValue(viewFile, '\\<\\?foreach select_items') === true, 'Key-value list whould be represented as "select_items"');
        that.testPagination(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runScrollGridView = function(){
    var that = this;
    var file = 'ScrollGridView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'header_title') === true, '<?var header_title?> should be present');
        ok(that.parseValue(viewFile, '\\<\\?foreach key_value_items') === true, 'Key-value list whould be represented as "key_value_items"');
        that.testPagination(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runScrollGridViewEx = function(){
    var that = this;
    var file = 'ScrollGridViewEx';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'header_title') === true, '<?var header_title?> should be present');
        ok(that.parseValue(viewFile, '\\<\\?foreach bttn_desc_items') === true, 'Key-value list whould be represented as "key_value_items"');
        that.testPagination(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runScrollGridYesNoView = function(){
    var that = this;
    var file = 'ScrollGridYesNoView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'header_title') === true, '<?var header_title?> should be present');
        ok(that.parseValue(viewFile, '\\<\\?foreach key_value_items') === true, 'Key-value list whould be represented as "key_value_items"');
        that.testPagination(viewFile);
        that.testNegativeButton(viewFile);
        that.testPositiveButton(viewFile);
        //that.testHiddenCancelBttn(viewFile); can be skipped because we have "cancel" in negative button
    });
};

VFI_UT.prototype.runScrollListView = function(){
    var that = this;
    var file = 'ScrollListView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        ok(that.parseVariable(viewFile, 'header_title') === true, '<?var header_title?> should be present');
        ok(that.parseValue(viewFile, '\\<\\?foreach select_items') === true, 'Key-value list whould be represented as "select_items"');
        that.testPagination(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runTextInputGridView = function(){
    var that = this;
    var file = 'TextInputGridView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        that.testHeaderWBodyHeader(viewFile);
        ok(that.parseValue(viewFile, '\\<\\?foreach key_value_items') === true, 'Key-value list whould be represented as "key_value_items"');
        that.testRegularInput(viewFile);
        that.testPositiveButton(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runTextInputView = function(){
    var that = this;
    var file = 'TextInputView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        that.testHeaderWBodyHeaderMessage(viewFile);
        that.testRegularInput(viewFile);
        that.testPositiveButton(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runSearchView = function(){
    var that = this;
    var file = 'SearchView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        that.testHeader(viewFile);
        that.testRegularInput(viewFile);
        that.testClearBttn(viewFile);
        that.testHiddenCancelBttn(viewFile);
    });
};

VFI_UT.prototype.runSearchResultView = function(){
    var that = this;
    var file = 'SearchResultView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        that.testPagination(viewFile);
        that.testNOCancelBttn(viewFile);
        
        //parsing for-each, should write more efficient way to do that
        ok(that.parseValue(viewFile, '\\<\\?foreach ui_buttons_list') === true, 'Key-value button list whould be represented as "ui_buttons_list"');
        ok(that.parseValue(viewFile, '[first_fltr_bttn]') === true, 'Every button should have "[first_fltr_bttn]" attribute');
        ok(that.parseValue(viewFile, '[access_key]') === true, 'Every button should have "[access_key]" attribute');
        ok(that.parseValue(viewFile, '[retcode]') === true, 'Every button should have "[retcode]" attribute');
        ok(that.parseValue(viewFile, '[text]') === true, 'Every button should have "[text]" attribute');
        ok(that.parseValue(viewFile, '[item_code]') === true, 'Every button should have "[item_code]" attribute');
        
    });
};

VFI_UT.prototype.runSplashView = function(){
    var that = this;
    var file = 'SplashView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
        
        that.testNOCancelBttn(viewFile);
        
        ok(that.parseVariable(viewFile, 'img_path') === true, '<?var img_path?> should be present');
        ok(that.parseVariable(viewFile, 'body_header') === true, '<?var body_header?> should be present');
        ok(that.parseVariable(viewFile, 'splash_progress') === true, '<?var splash_progress?> should be present');
        
    });
};

VFI_UT.prototype.runScreenSaverView = function(){
    var that = this;
    var file = 'ScreenSaverView';
    return QUnit.test(file, function() {
        var view = that.folderPath +'/Htmls/'+ file +'/'+ file +'.html';
        var viewFile = that.getFile(view);
                
        ok(that.parseVariable(viewFile, 'img_path') === true, '<?var img_path?> should be present');
        that.testHiddenCancelBttn(viewFile);
        
        ok(that.parseValue(viewFile, 'accesskey="&#8;"') === true, 'There should be a button with accesskey="&#8;" attribute');
        ok(that.parseValue(viewFile, 'accesskey="&#13;"') === true, 'There should be a button with accesskey="&#13;" attribute');
        ok(that.parseValue(viewFile, 'accesskey="1"') === true, 'There should be a button with accesskey="1" attribute');
        ok(that.parseValue(viewFile, 'accesskey="2"') === true, 'There should be a button with accesskey="2" attribute');
        ok(that.parseValue(viewFile, 'accesskey="3"') === true, 'There should be a button with accesskey="3" attribute');
        ok(that.parseValue(viewFile, 'accesskey="4"') === true, 'There should be a button with accesskey="4" attribute');
        ok(that.parseValue(viewFile, 'accesskey="5"') === true, 'There should be a button with accesskey="5" attribute');
        ok(that.parseValue(viewFile, 'accesskey="6"') === true, 'There should be a button with accesskey="6" attribute');
        ok(that.parseValue(viewFile, 'accesskey="7"') === true, 'There should be a button with accesskey="7" attribute');
        ok(that.parseValue(viewFile, 'accesskey="8"') === true, 'There should be a button with accesskey="8" attribute');
        ok(that.parseValue(viewFile, 'accesskey="9"') === true, 'There should be a button with accesskey="9" attribute');
        ok(that.parseValue(viewFile, 'accesskey="0"') === true, 'There should be a button with accesskey="0" attribute');
        
    });
};