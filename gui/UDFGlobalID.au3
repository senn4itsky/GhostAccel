#include-once

; #INDEX# =======================================================================================================================
; Title .........: UDF Global ID
; AutoIt Version : 3.2.10++
; Description ...: Functions to create/destroy a unique id for the UDFs.
; Author(s) .....: Valik, Gary Frost
; ===============================================================================================================================

; #VARIABLES# ===================================================================================================================
Global $__g_aUDFGlobalID[1] = [0]
; ===============================================================================================================================

; #CURRENT# =====================================================================================================================
; _UDF_GetNextGlobalID
; _UDF_ReleaseGlobalID
; ===============================================================================================================================

; #FUNCTION# ====================================================================================================================
; Name...........: _UDF_GetNextGlobalID
; Description ...: Returns the next available global id.
; Syntax.........: _UDF_GetNextGlobalID($hWnd)
; Parameters ....: $hWnd        - Handle of the control using the Global ID
; Return values .: Success      - The next available global id
; Author ........: Valik
; Modified.......: Gary Frost
; Remarks .......: This function is used internally by UDF developers and should not be used outside of a UDF
; Related .......: _UDF_ReleaseGlobalID
; Link ..........:
; Example .......:
; ===============================================================================================================================
Func _UDF_GetNextGlobalID($hWnd)
	Local $iUDF_ID = 0
	Local $iUDF_Limit = UBound($__g_aUDFGlobalID)
	Local $iUDF_Element = 0

	For $i = 0 To $iUDF_Limit - 1
		If $__g_aUDFGlobalID[$i] = 0 Then
			$__g_aUDFGlobalID[$i] = $hWnd
			$iUDF_ID = $i
			ExitLoop
		ElseIf $i = $iUDF_Limit - 1 Then
			ReDim $__g_aUDFGlobalID[$iUDF_Limit + 1]
			$__g_aUDFGlobalID[$iUDF_Limit] = $hWnd
			$iUDF_ID = $iUDF_Limit
			ExitLoop
		EndIf
	Next

	Return SetExtended($iUDF_ID, $hWnd)
EndFunc   ;==>_UDF_GetNextGlobalID

; #FUNCTION# ====================================================================================================================
; Name...........: _UDF_ReleaseGlobalID
; Description ...: Releases a global id when the control is deleted.
; Syntax.........: _UDF_ReleaseGlobalID($hWnd)
; Parameters ....: $hWnd        - Handle of the control using the Global ID
; Return values .: Success      - True
;                  Failure      - False
; Author ........: Valik
; Modified.......: Gary Frost
; Remarks .......: This function is used internally by UDF developers and should not be used outside of a UDF
; Related .......: _UDF_GetNextGlobalID
; Link ..........:
; Example .......:
; ===============================================================================================================================
Func _UDF_ReleaseGlobalID($hWnd)
	Local $iUDF_Index = 0

	For $i = 0 To UBound($__g_aUDFGlobalID) - 1
		If $__g_aUDFGlobalID[$i] = $hWnd Then
			$__g_aUDFGlobalID[$i] = 0
			$iUDF_Index += 1
		EndIf
	Next
	Return SetExtended($iUDF_Index, $iUDF_Index > 0)
EndFunc   ;==>_UDF_ReleaseGlobalID
