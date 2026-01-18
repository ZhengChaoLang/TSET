/**
  ******************************************************************************
  * @file    usbd_hid.c
  * @author  MCD Application Team
  * @brief   This file provides the HID core functions.
  *
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2015 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  * @verbatim
  *
  *          ===================================================================
  *                                HID Class  Description
  *          ===================================================================
  *           This module manages the HID class V1.11 following the "Device Class Definition
  *           for Human Interface Devices (HID) Version 1.11 Jun 27, 2001".
  *           This driver implements the following aspects of the specification:
  *             - The Boot Interface Subclass
  *             - The Mouse protocol
  *             - Usage Page : Generic Desktop
  *             - Usage : Joystick
  *             - Collection : Application
  *
  * @note     In HS mode and when the DMA is used, all variables and data structures
  *           dealing with the DMA during the transaction process should be 32-bit aligned.
  *
  *
  *  @endverbatim
  *
  ******************************************************************************
  */

/* BSPDependencies
- "stm32xxxxx_{eval}{discovery}{nucleo_144}.c"
- "stm32xxxxx_{eval}{discovery}_io.c"
EndBSPDependencies */

/* Includes ------------------------------------------------------------------*/
#include "usbd_hid.h"
#include "usbd_ctlreq.h"


/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */


/** @defgroup USBD_HID
  * @brief usbd core module
  * @{
  */

/** @defgroup USBD_HID_Private_TypesDefinitions
  * @{
  */
/**
  * @}
  */


/** @defgroup USBD_HID_Private_Defines
  * @{
  */

/**
  * @}
  */


/** @defgroup USBD_HID_Private_Macros
  * @{
  */
/**
  * @}
  */


/** @defgroup USBD_HID_Private_FunctionPrototypes
  * @{
  */

static uint8_t USBD_HID_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_HID_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx);
static uint8_t USBD_HID_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);
static uint8_t USBD_HID_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum);
static uint8_t USBD_CUSTOM_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum);
#ifndef USE_USBD_COMPOSITE
static uint8_t *USBD_HID_GetFSCfgDesc(uint16_t *length);
static uint8_t *USBD_HID_GetHSCfgDesc(uint16_t *length);
static uint8_t *USBD_HID_GetOtherSpeedCfgDesc(uint16_t *length);
static uint8_t *USBD_HID_GetDeviceQualifierDesc(uint16_t *length);

#endif /* USE_USBD_COMPOSITE  */
/**
  * @}
  */

/** @defgroup USBD_HID_Private_Variables
  * @{
  */

USBD_ClassTypeDef USBD_HID =
{
  USBD_HID_Init,
  USBD_HID_DeInit,
  USBD_HID_Setup,
  NULL,              /* EP0_TxSent */
  NULL,              /* EP0_RxReady */
  USBD_HID_DataIn,   /* DataIn */
  USBD_CUSTOM_HID_DataOut,              /* DataOut */
  NULL,              /* SOF */
  NULL,
  NULL,
#ifdef USE_USBD_COMPOSITE
  NULL,
  NULL,
  NULL,
  NULL,
#else
  USBD_HID_GetHSCfgDesc,
  USBD_HID_GetFSCfgDesc,
  USBD_HID_GetOtherSpeedCfgDesc,
  USBD_HID_GetDeviceQualifierDesc,
#endif /* USE_USBD_COMPOSITE  */
};

#ifndef USE_USBD_COMPOSITE
/* USB HID device FS Configuration Descriptor */
__ALIGN_BEGIN static uint8_t USBD_HID_CfgDesc[USB_HID_CONFIG_DESC_SIZ] __ALIGN_END =
{
0x09,                                               /* bLength: Configuration Descriptor size */
  USB_DESC_TYPE_CONFIGURATION,                        /* bDescriptorType: Configuration */
  LOBYTE(USB_HID_CONFIG_DESC_SIZ),             /* wTotalLength: Bytes returned */
  HIBYTE(USB_HID_CONFIG_DESC_SIZ),
  0x02,//0x01,                                               /* bNumInterfaces: 2 interfaces */
  0x01,                                               /* bConfigurationValue: Configuration value */
  0x00,                                               /* iConfiguration: Index of string descriptor
                                                         describing the configuration */
#if (USBD_SELF_POWERED == 1U)
  0xC0,                                               /* bmAttributes: Bus Powered according to user configuration */
#else
  0x80,                                               /* bmAttributes: Bus Powered according to user configuration */
#endif /* USBD_SELF_POWERED */
  USBD_MAX_POWER,                                     /* MaxPower (mA) */

  /************** Descriptor of Audio Control Interface ****************/
  /* 09 */
  0x09,                                               /* bLength: Interface Descriptor size*/
  USB_DESC_TYPE_INTERFACE,                            /* bDescriptorType: Interface descriptor type */
  0x00,                                               /* bInterfaceNumber: Number of Interface */
  0x00,                                               /* bAlternateSetting: Alternate setting */
  0x00,                                               /* bNumEndpoints*/
  0x01,                                               /* bInterfaceClass: Audio */
  0x01,                                               /* bInterfaceSubClass: Audio Control */
  0x00,                                               /* nInterfaceProtocol: None */
  0x00,                                               /* iInterface: Index of string descriptor */
 
  /**************** Class-specific AC Interface Descriptor ******************/
  //���ģ�����Ƶ���ƽӿ�������
  /* 18 */

  0x09,         /*bLength: Interface Descriptor size*/

  0x24,         /*bDescriptorType: Class-specific interface descriptor type*/

  0x01,         /*bDescriptorSubType: Header*/

  0x00,         /*bcdADC: Revision of class specification - 1.0*/

  0x01,

  0x09,         /*wTotalLength: Total size of class specific discriptor*/

  0x00,

  0x01,         /*bInCollection: Number of streaming interfaces*/

  0x01,         /*baInterfaceNr : MIDIStreaming interface 1 belongs to

                                  this AudioControl interface*/
  
  /*------------------------------------------------------------------------------------------*/
  /************** Descriptor of MIDI Streaming Interface ****************/
  //���ģ�����Ƶ midi �ӿ�������
  /* 27 */
  0x09,                                               /* bLength: Interface Descriptor size*/
  USB_DESC_TYPE_INTERFACE,                            /* bDescriptorType: Interface descriptor type */
  0x01,                                               /* bInterfaceNumber: Number of Interface */
  0x00,                                               /* bAlternateSetting: Alternate setting */
  0x02,                                               /* bNumEndpoints*/
  0x01,                                               /* bInterfaceClass: Audio */
  0x03,                                               /* bInterfaceSubClass: MIDI Streaming */
  0x00,                                               /* nInterfaceProtocol: None */
  0x00,                                               /* iInterface: Index of string descriptor */
  /**************** Class-specific MIDI Streaming Interface Descriptor ******************/
  /* 36 */
  //���ģ���������Ƶ midi������
  0x07,         /*bLength: Interface Descriptor size*/

  0x24,         /*bDescriptorType: Class-specific interface descriptor type*/

  0x01,         /*bDescriptorSubType: MS Header*/

  0x00,         /*bcdADC: Revision of class specification*/

  0x01,

  0x25,         /*wTotalLength: Total size of class specific discriptor*/

  0x00,

      /********************MIDI jack �����Ƕ�������� *************************/
  /* 43 */
  0x06,                                               /* bLength: MIDI Jack Descriptor size */
  0x24,                                              /* bDescriptorType: MIDI Class-Specific Descriptor */
  0x02,                                               /* bDescriptorSubType: MIDI Input Jack */
  0x01,                                               /* bJackType: Embedded */
  0x01,                                               /* bJackID: Unique ID for the Jack */
  0x00,                                               /* bDescriptorType */
 
        /********************MIDI jack �ⲿ����������� *************************/
  /* 49 */
  0x06,                                               /* bLength: MIDI Jack Descriptor size */
  0x24,                                              /* bDescriptorType: MIDI Class-Specific Descriptor */
  0x02,                                               /* bDescriptorSubType: MIDI Input Jack */
  0x02,                                               /* bJackType: External */
  0x02,                                               /* bJackID: Unique ID for the Jack */  
  0x00,
        /********************MIDI jack ��Ƕ��� *************************/
        //55
  0x09,                                               /* bLength: MIDI Jack Descriptor size */
  0x24,                                              /* bDescriptorType: MIDI Class-Specific Descriptor */
  0x03,                                               /* bDescriptorSubType: MIDI Output Jack */
  0x01,                                               /* bJackType: Embedded */
  0x03,                                               /* bJackID: Unique ID for the Jack */  
  0x01,
  0x02,
  0x01,
  0x00,
 
        /********************MIDI jack �ⲿ��� *************************/
  /* 64 */
  0x09,                                               /* bLength: MIDI Jack Descriptor size */
  0x24,                                              /* bDescriptorType: MIDI Class-Specific Descriptor */
  0x03,                                               /* bDescriptorSubType: MIDI Output Jack */
  0x02,                                               /* bJackType: External */
  0x04,                                               /* bJackID: Unique ID for the Jack */  
  0x01,
  0x01,
  0x01,
  0x00,
 
  /******************** Descriptor of MIDI Device endpoints ********************/
  /* 73 */
  /* --------------   ��׼�˵�������    ------------------------------ */
  0x07,                                               /* bLength: Endpoint Descriptor size */
  USB_DESC_TYPE_ENDPOINT,                             /* bDescriptorType: */

  HID_EPIN_ADDR,                                                /* bEndpointAddress: Endpoint Address (IN) */
  0x02,                                               /* bmAttributes: Bulk endpoint */
  HID_EPIN_SIZE,                                               /* wMaxPacketSize: 64 Bytes max */
  0x00,
  0x00,                                               /* bInterval: Polling Interval */
  //--------- midi ������˵������� --------------
  //80
  0x05,
  0x25,                                               //MIDI����Ƕ����˵�������  
  0x01,
  0x01,
  0x03,                                              //ID    //?MIDI����Ƕ����˵�ID
  //TODO: ���Ӹ�����
   // --------------   ��׼�˵�������    ------------------------------
  /* 85*/
  0x07,                                               /* bLength: Endpoint Descriptor size */
  USB_DESC_TYPE_ENDPOINT,                             /* bDescriptorType: */
 
  HID_EPOUT_ADDR,                                                /* bEndpointAddress: Endpoint Address (OUT) */
  0x02,                                               /* bmAttributes: Bulk endpoint */
  HID_EPOUT_SIZE,                                               /* wMaxPacketSize: 64 Bytes max */
  0x00,
  0x00,                                               /* bInterval: Polling Interval */
  //--------- midi ������˵������� --------------
  //92
  0x05,
  0x25,                                               //MIDI����Ƕ����˵�������
  0x01,
  0x01,
  0x01,                                               //ID  //?MIDI����Ƕ����˵�ID
  //TODO: ���Ӹ�����
  /* 97*/
};
#endif /* USE_USBD_COMPOSITE  */

/* USB HID device Configuration Descriptor */
__ALIGN_BEGIN static uint8_t USBD_HID_Desc[USB_HID_DESC_SIZ] __ALIGN_END =
{
  /* 18 */
  0x09,                                               /* bLength: HID Descriptor size */
  HID_DESCRIPTOR_TYPE,                                /* bDescriptorType: HID */
  0x11,                                               /* bcdHID: HID Class Spec release number */
  0x01,
  0x00,                                               /* bCountryCode: Hardware target country */
  0x01,                                               /* bNumDescriptors: Number of HID class descriptors to follow */
  0x22,                                               /* bDescriptorType */
  HID_MOUSE_REPORT_DESC_SIZE,                         /* wItemLength: Total length of Report descriptor */
  0x00,
};

#ifndef USE_USBD_COMPOSITE
/* USB Standard Device Descriptor */
__ALIGN_BEGIN static uint8_t USBD_HID_DeviceQualifierDesc[USB_LEN_DEV_QUALIFIER_DESC] __ALIGN_END =
{
  USB_LEN_DEV_QUALIFIER_DESC,
  USB_DESC_TYPE_DEVICE_QUALIFIER,
  0x00,
  0x02,
  0x00,
  0x00,
  0x00,
  0x40,
  0x01,
  0x00,
};
#endif /* USE_USBD_COMPOSITE  */

__ALIGN_BEGIN static uint8_t HID_MOUSE_ReportDesc[HID_MOUSE_REPORT_DESC_SIZE] __ALIGN_END =
{
  0x05, 0x01,        /* Usage Page (Generic Desktop Ctrls)     */
  0x09, 0x02,        /* Usage (Mouse)                          */
  0xA1, 0x01,        /* Collection (Application)               */
  0x09, 0x01,        /*   Usage (Pointer)                      */
  0xA1, 0x00,        /*   Collection (Physical)                */
  0x05, 0x09,        /*     Usage Page (Button)                */
  0x19, 0x01,        /*     Usage Minimum (0x01)               */
  0x29, 0x03,        /*     Usage Maximum (0x03)               */
  0x15, 0x00,        /*     Logical Minimum (0)                */
  0x25, 0x01,        /*     Logical Maximum (1)                */
  0x95, 0x03,        /*     Report Count (3)                   */
  0x75, 0x01,        /*     Report Size (1)                    */
  0x81, 0x02,        /*     Input (Data,Var,Abs)               */
  0x95, 0x01,        /*     Report Count (1)                   */
  0x75, 0x05,        /*     Report Size (5)                    */
  0x81, 0x01,        /*     Input (Const,Array,Abs)            */
  0x05, 0x01,        /*     Usage Page (Generic Desktop Ctrls) */
  0x09, 0x30,        /*     Usage (X)                          */
  0x09, 0x31,        /*     Usage (Y)                          */
  0x09, 0x38,        /*     Usage (Wheel)                      */
  0x15, 0x81,        /*     Logical Minimum (-127)             */
  0x25, 0x7F,        /*     Logical Maximum (127)              */
  0x75, 0x08,        /*     Report Size (8)                    */
  0x95, 0x03,        /*     Report Count (3)                   */
  0x81, 0x06,        /*     Input (Data,Var,Rel)               */
  0xC0,              /*   End Collection                       */
  0x09, 0x3C,        /*   Usage (Motion Wakeup)                */
  0x05, 0xFF,        /*   Usage Page (Reserved 0xFF)           */
  0x09, 0x01,        /*   Usage (0x01)                         */
  0x15, 0x00,        /*   Logical Minimum (0)                  */
  0x25, 0x01,        /*   Logical Maximum (1)                  */
  0x75, 0x01,        /*   Report Size (1)                      */
  0x95, 0x02,        /*   Report Count (2)                     */
  0xB1, 0x22,        /*   Feature (Data,Var,Abs,NoWrp)         */
  0x75, 0x06,        /*   Report Size (6)                      */
  0x95, 0x01,        /*   Report Count (1)                     */
  0xB1, 0x01,        /*   Feature (Const,Array,Abs,NoWrp)      */
  0xC0               /* End Collection                         */
};

static uint8_t HIDInEpAdd = HID_EPIN_ADDR;
static uint8_t HIDOutEpAdd = HID_EPOUT_ADDR;

/**
  * @}
  */

/** @defgroup USBD_HID_Private_Functions
  * @{
  */

/**
  * @brief  USBD_HID_Init
  *         Initialize the HID interface
  * @param  pdev: device instance
  * @param  cfgidx: Configuration index
  * @retval status
  */
static uint8_t USBD_HID_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  UNUSED(cfgidx);

  USBD_HID_HandleTypeDef *hmidi;

  hmidi = (USBD_HID_HandleTypeDef *)USBD_malloc(sizeof(USBD_HID_HandleTypeDef));

  if (hmidi == NULL)
  {
    pdev->pClassDataCmsit[pdev->classId] = NULL;
    return (uint8_t)USBD_EMEM;
  }

  pdev->pClassDataCmsit[pdev->classId] = (void *)hmidi;
  pdev->pClassData = pdev->pClassDataCmsit[pdev->classId];

//#ifdef USE_USBD_COMPOSITE
//  /* Get the Endpoints addresses allocated for this class instance */
//  HIDInEpAdd  = USBD_CoreGetEPAdd(pdev, USBD_EP_IN, USBD_EP_TYPE_INTR, (uint8_t)pdev->classId);
//#endif /* USE_USBD_COMPOSITE */


  /* Open EP IN */
  (void)USBD_LL_OpenEP(pdev, HIDInEpAdd, USBD_EP_TYPE_BULK, HID_EPIN_SIZE);
  pdev->ep_in[HIDInEpAdd & 0xFU].is_used = 1U;
  
    /* Open EP IN */
  (void)USBD_LL_OpenEP(pdev, HIDOutEpAdd, USBD_EP_TYPE_BULK, HID_EPOUT_SIZE);
  pdev->ep_out[HIDOutEpAdd & 0xFU].is_used = 1U;

  hmidi->state = USBD_HID_IDLE;

  return (uint8_t)USBD_OK;
}

/**
  * @brief  USBD_HID_DeInit
  *         DeInitialize the HID layer
  * @param  pdev: device instance
  * @param  cfgidx: Configuration index
  * @retval status
  */
static uint8_t USBD_HID_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
  UNUSED(cfgidx);

#ifdef USE_USBD_COMPOSITE
  /* Get the Endpoints addresses allocated for this class instance */
  HIDInEpAdd  = USBD_CoreGetEPAdd(pdev, USBD_EP_IN, USBD_EP_TYPE_BULK, (uint8_t)pdev->classId);
  HIDOutEpAdd = USBD_CoreGetEPAdd(pdev, USBD_EP_OUT, USBD_EP_TYPE_BULK, (uint8_t)pdev->classId);  
#endif /* USE_USBD_COMPOSITE */

  /* Close HID EPs */
  (void)USBD_LL_CloseEP(pdev, HIDInEpAdd);
  pdev->ep_in[HIDInEpAdd & 0xFU].is_used = 0U;


  /* Close HID EPs */
  (void)USBD_LL_CloseEP(pdev, HIDOutEpAdd);
  pdev->ep_out[HIDOutEpAdd & 0xFU].is_used = 0U;
 
    
  /* Free allocated memory */
  if (pdev->pClassDataCmsit[pdev->classId] != NULL)
  {
    (void)USBD_free(pdev->pClassDataCmsit[pdev->classId]);
    pdev->pClassDataCmsit[pdev->classId] = NULL;
  }
  

  return (uint8_t)USBD_OK;
}

/**
  * @brief  USBD_HID_Setup
  *         处理HID类设备的USB设置请求
  * @param  pdev: USB设备句柄实例
  * @param  req: USB设置请求结构，包含主机发送的请求信息
  * @retval uint8_t: USB状态码（USBD_OK或USBD_FAIL）
  */
static uint8_t USBD_HID_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{
  /* 获取HID类数据句柄 */
  USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassDataCmsit[pdev->classId];
  USBD_StatusTypeDef ret = USBD_OK;  /* 初始化返回状态为成功 */
  uint16_t len;                      /* 数据长度 */
  uint8_t *pbuf;                     /* 数据缓冲区指针 */
  uint16_t status_info = 0U;         /* 状态信息，默认为0 */

  /* 检查HID句柄是否为空 */
  if (hhid == NULL)
  {
    return (uint8_t)USBD_FAIL;  /* 句柄为空，返回失败 */
  }

  /* 根据请求类型掩码判断请求类型 */
  switch (req->bmRequest & USB_REQ_TYPE_MASK)
  {
    case USB_REQ_TYPE_CLASS :  /* 类请求 - 处理HID特定请求 */
      switch (req->bRequest)
      {
        case USBD_HID_REQ_SET_PROTOCOL:  ///< 设置协议请求
          hhid->Protocol = (uint8_t)(req->wValue);  /* 保存协议类型 */
          break;

        case USBD_HID_REQ_GET_PROTOCOL:  ///< 获取协议请求
          /* 向主机发送当前协议类型（1字节） */
          (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->Protocol, 1U);
          break;

        case USBD_HID_REQ_SET_IDLE:  ///< 设置空闲状态请求
          /* 保存空闲状态值（从wValue的高字节获取） */
          hhid->IdleState = (uint8_t)(req->wValue >> 8);
          break;

        case USBD_HID_REQ_GET_IDLE:  ///< 获取空闲状态请求
          /* 向主机发送当前空闲状态（1字节） */
          (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->IdleState, 1U);
          break;

        default:  /* 未知的类请求 */
          USBD_CtlError(pdev, req);  /* 处理USB控制传输错误 */
          ret = USBD_FAIL;           /* 设置返回状态为失败 */
          break;
      }
      break;
    case USB_REQ_TYPE_STANDARD:  /* 标准请求 - 处理USB标准请求 */
      switch (req->bRequest)
      {
        case USB_REQ_GET_STATUS:  ///< 获取状态请求
          if (pdev->dev_state == USBD_STATE_CONFIGURED)  /* 设备已配置 */
          {
            /* 向主机发送状态信息（2字节，这里默认为0） */
            (void)USBD_CtlSendData(pdev, (uint8_t *)&status_info, 2U);
          }
          else  /* 设备未配置 */
          {
            USBD_CtlError(pdev, req);  /* 处理USB控制传输错误 */
            ret = USBD_FAIL;           /* 设置返回状态为失败 */
          }
          break;

        case USB_REQ_GET_DESCRIPTOR:  ///< 获取描述符请求
          if ((req->wValue >> 8) == HID_REPORT_DESC)  /* HID报告描述符请求 */
          {
            /* 计算传输长度（取报告描述符大小和请求长度的较小值） */
            len = MIN(HID_MOUSE_REPORT_DESC_SIZE, req->wLength);
            pbuf = HID_MOUSE_ReportDesc;  /* 指向鼠标报告描述符 */
          }
          else if ((req->wValue >> 8) == HID_DESCRIPTOR_TYPE)  /* HID描述符请求 */
          {
            pbuf = USBD_HID_Desc;  /* 指向HID描述符 */
            /* 计算传输长度（取HID描述符大小和请求长度的较小值） */
            len = MIN(USB_HID_DESC_SIZ, req->wLength);
          }
          else  /* 未知的描述符请求 */
          {
            USBD_CtlError(pdev, req);  /* 处理USB控制传输错误 */
            ret = USBD_FAIL;           /* 设置返回状态为失败 */
            break;
          }
          /* 向主机发送请求的描述符数据 */
          (void)USBD_CtlSendData(pdev, pbuf, len);
          break;

        case USB_REQ_GET_INTERFACE :  ///< 获取接口请求
          if (pdev->dev_state == USBD_STATE_CONFIGURED)  /* 设备已配置 */
          {
            /* 向主机发送当前接口的备用设置值 */
            (void)USBD_CtlSendData(pdev, (uint8_t *)&hhid->AltSetting, 1U);
          }
          else  /* 设备未配置 */
          {
            USBD_CtlError(pdev, req);  /* 处理USB控制传输错误 */
            ret = USBD_FAIL;           /* 设置返回状态为失败 */
          }
          break;

        case USB_REQ_SET_INTERFACE:  ///< 设置接口请求
          if (pdev->dev_state == USBD_STATE_CONFIGURED)  /* 设备已配置 */
          {
            /* 保存主机指定的接口备用设置值 */
            hhid->AltSetting = (uint8_t)(req->wValue);
          }
          else  /* 设备未配置 */
          {
            USBD_CtlError(pdev, req);  /* 处理USB控制传输错误 */
            ret = USBD_FAIL;           /* 设置返回状态为失败 */
          }
          break;

        case USB_REQ_CLEAR_FEATURE:  ///< 清除特性请求
          /* 此处未实现具体处理 */
          break;

        default:  /* 未知的标准请求 */
          USBD_CtlError(pdev, req);  /* 处理USB控制传输错误 */
          ret = USBD_FAIL;           /* 设置返回状态为失败 */
          break;
      }
      break;

    default:  /* 未知的请求类型 */
      USBD_CtlError(pdev, req);  /* 处理USB控制传输错误 */
      ret = USBD_FAIL;           /* 设置返回状态为失败 */
      break;
  }

  return (uint8_t)ret;  /* 返回处理结果 */
}


/**
  * @brief  USBD_HID_SendReport
  *         Send HID Report
  * @param  pdev: device instance
  * @param  buff: pointer to report
  * @param  ClassId: The Class ID
  * @retval status
  */
#ifdef USE_USBD_COMPOSITE
uint8_t USBD_HID_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report, uint16_t len, uint8_t ClassId)
{
  USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassDataCmsit[ClassId];
#else
uint8_t USBD_HID_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report, uint16_t len)
{
  USBD_HID_HandleTypeDef *hhid = (USBD_HID_HandleTypeDef *)pdev->pClassDataCmsit[pdev->classId];
#endif /* USE_USBD_COMPOSITE */

  if (hhid == NULL)
  {
    return (uint8_t)USBD_FAIL;
  }

#ifdef USE_USBD_COMPOSITE
  /* Get the Endpoints addresses allocated for this class instance */
  HIDInEpAdd = USBD_CoreGetEPAdd(pdev, USBD_EP_IN, USBD_EP_TYPE_INTR, ClassId);
#endif /* USE_USBD_COMPOSITE */

  if (pdev->dev_state == USBD_STATE_CONFIGURED)
  {
    if (hhid->state == USBD_HID_IDLE)
    {
      hhid->state = USBD_HID_BUSY;
      (void)USBD_LL_Transmit(pdev, HIDInEpAdd, report, len);
    }
  }

  return (uint8_t)USBD_OK;
}

/**
  * @brief  USBD_HID_GetPollingInterval
  *         return polling interval from endpoint descriptor
  * @param  pdev: device instance
  * @retval polling interval
  */
uint32_t USBD_HID_GetPollingInterval(USBD_HandleTypeDef *pdev)
{
  uint32_t polling_interval;

  /* HIGH-speed endpoints */
  if (pdev->dev_speed == USBD_SPEED_HIGH)
  {
    /* Sets the data transfer polling interval for high speed transfers.
     Values between 1..16 are allowed. Values correspond to interval
     of 2 ^ (bInterval-1). This option (8 ms, corresponds to HID_HS_BINTERVAL */
    polling_interval = (((1U << (HID_HS_BINTERVAL - 1U))) / 8U);
  }
  else   /* LOW and FULL-speed endpoints */
  {
    /* Sets the data transfer polling interval for low and full
    speed transfers */
    polling_interval =  HID_FS_BINTERVAL;
  }

  return ((uint32_t)(polling_interval));
}

#ifndef USE_USBD_COMPOSITE
/**
  * @brief  USBD_HID_GetCfgFSDesc
  *         return FS configuration descriptor
  * @param  speed : current device speed
  * @param  length : pointer data length
  * @retval pointer to descriptor buffer
  */
static uint8_t *USBD_HID_GetFSCfgDesc(uint16_t *length)
{
  *length = (uint16_t)sizeof(USBD_HID_CfgDesc);
  return USBD_HID_CfgDesc;
}

/**
  * @brief  USBD_HID_GetCfgHSDesc
  *         return HS configuration descriptor
  * @param  speed : current device speed
  * @param  length : pointer data length
  * @retval pointer to descriptor buffer
  */
static uint8_t *USBD_HID_GetHSCfgDesc(uint16_t *length)
{
  *length = (uint16_t)sizeof(USBD_HID_CfgDesc);
  return USBD_HID_CfgDesc;
}

/**
  * @brief  USBD_HID_GetOtherSpeedCfgDesc
  *         return other speed configuration descriptor
  * @param  speed : current device speed
  * @param  length : pointer data length
  * @retval pointer to descriptor buffer
  */
static uint8_t *USBD_HID_GetOtherSpeedCfgDesc(uint16_t *length)
{
  USBD_EpDescTypeDef *pEpDesc = USBD_GetEpDesc(USBD_HID_CfgDesc, HID_EPIN_ADDR);

  if (pEpDesc != NULL)
  {
    pEpDesc->bInterval = HID_FS_BINTERVAL;
  }

  *length = (uint16_t)sizeof(USBD_HID_CfgDesc);
  return USBD_HID_CfgDesc;
}
#endif /* USE_USBD_COMPOSITE  */


/**
  * @brief  USBD_HID_DataIn
  *         handle data IN Stage
  * @param  pdev: device instance
  * @param  epnum: endpoint index
  * @retval status
  */
static uint8_t USBD_HID_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  UNUSED(epnum);
  /* Ensure that the FIFO is empty before a new transfer, this condition could
  be caused by  a new transfer before the end of the previous transfer */
  ((USBD_HID_HandleTypeDef *)pdev->pClassDataCmsit[pdev->classId])->state = USBD_HID_IDLE;

  return (uint8_t)USBD_OK;
}

/**
  * @brief  USBD_CUSTOM_HID_DataOut
  *         handle data OUT Stage
  * @param  pdev: device instance
  * @param  epnum: endpoint index
  * @retval status
  */
static uint8_t USBD_CUSTOM_HID_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  UNUSED(epnum);
  USBD_HID_HandleTypeDef *hhid;

  if (pdev->pClassDataCmsit[pdev->classId] == NULL)
  {
    return (uint8_t)USBD_FAIL;
  }

  hhid = (USBD_HID_HandleTypeDef *)pdev->pClassDataCmsit[pdev->classId];

  /* USB data will be immediately processed, this allow next USB traffic being
  NAKed till the end of the application processing */


  //((USBD_HID_HandleTypeDef *)pdev->pUserData[pdev->classId]) =;



  return (uint8_t)USBD_OK;
}


#ifndef USE_USBD_COMPOSITE
/**
  * @brief  DeviceQualifierDescriptor
  *         return Device Qualifier descriptor
  * @param  length : pointer data length
  * @retval pointer to descriptor buffer
  */
static uint8_t *USBD_HID_GetDeviceQualifierDesc(uint16_t *length)
{
  *length = (uint16_t)sizeof(USBD_HID_DeviceQualifierDesc);

  return USBD_HID_DeviceQualifierDesc;
}
#endif /* USE_USBD_COMPOSITE  */
/**
  * @}
  */


/**
  * @}
  */


/**
  * @}
  */