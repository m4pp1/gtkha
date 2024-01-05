#include "refresh.h"
#include "uidevice.h" // use gEnabledDevices[] directly, bit weird
#include "jsonbuf.h"
#include "sources/source.h"

//
//
//

RefreshHandler gRefreshHandler;

//
//
//

MessageHandler* RefreshMessage::GetHandler()
{
  return &gRefreshHandler;
}

//
//
//

RefreshHandler::RefreshHandler()
{
  #ifdef LAZY_START
  mSecondsSinceRefresh = 1000.0f; // refresh immediately!
  #endif
}

void RefreshHandler::Queue()
{
  std::lock_guard<std::mutex> lock(mDataMutex);
  if (mData.mState == State::Idle)
    _Queue();
  else
    printf("refresh: ignored - busy\n");
}

void RefreshHandler::_Queue()
{
  assert(mData.mState == State::Idle);
  mData.mState = State::WaitingForThread;

  #ifdef QUEUE_MESSAGE_DEBUG
  printf("refresh: queued\n");
  #endif

  Worker::QueueMessage(new RefreshMessage);

  for(UIDevice& enabledDevice : gEnabledDevices)
    enabledDevice.SetRefreshing(true);
}

bool RefreshHandler::HandleMessage(std::shared_ptr<Message> message)
{
  {
    std::lock_guard<std::mutex> lock(mDataMutex);
    assert(mData.mState == State::WaitingForThread);
    mData.mState = State::BuildingResults;
  }

  #ifdef QUEUE_MESSAGE_DEBUG
  printf("refresh: started\n");
  #endif

  JsonBuf jsonBuf;
  std::vector<Device*> newDevices;
  for(Source* source : *mSources) // TODO: read is outside a mutex lock
    source->Populate(jsonBuf, newDevices);

  {
    std::lock_guard<std::mutex> lock(mDataMutex);
    mData.mNewDevices = newDevices;
    mData.mState = State::ResultsWaiting;
  }

  #ifdef QUEUE_MESSAGE_DEBUG
  printf("refresh: finished\n");
  #endif

  return true;
}

// called once per second
bool RefreshHandler::Tick()
{
  bool applyRefresh = false;

  std::lock_guard<std::mutex> lock(mDataMutex);
  printf("refresh: Tick() state=%d\n", mData.mState);
  if (mData.mState == State::ResultsWaiting)
  {
    #ifdef QUEUE_MESSAGE_DEBUG
    printf("refresh: applying\n");
    #endif

    for(Device* newDevice : mData.mNewDevices)
    {
      // if this is a known device
      #ifdef LAZY_START
      // ignore FindDeviceForID() and read gEnabledDevices[] directly
      UIDevice* oldEnabledDevice = nullptr;
      for(UIDevice& oldDevice : gEnabledDevices)
      {
        // get value set in InitEnabledDevices
        std::string oldDeviceName = oldDevice.mDevice->mIDStr;
        // match using same logic as GetFriendlyNameIfEnabled() 
        // calls in original InitEnabledDevices() code
        // TODO: multiple keys is bad
        if (newDevice->mIDStr == oldDeviceName || newDevice->mName == oldDeviceName)
          oldEnabledDevice = &oldDevice;
      }
      /*printf("refresh: data available for (%s/%s) oldEnabledDevice=%p\n", 
        newDevice->mIDStr.c_str(),
        newDevice->mName.c_str(),
        oldEnabledDevice);*/
      if (oldEnabledDevice)
      #else
      if (UIDevice* oldEnabledDevice = FindDeviceForID(newDevice->mIDInt))
      #endif
      {
        /*printf("updating device!\n");*/

        // tell the source to update the devices state from the new state
        Device* oldDevice = oldEnabledDevice->mDevice;
        oldDevice->UpdateStateFrom(*newDevice);

        // re-fetch the ui state
        UIState uiState;
        uiState.mText = oldDevice->mName;
        oldDevice->GetState(uiState);

        // apply it
        oldEnabledDevice->WriteStateToUI(uiState, true);
      }

      // delete the temp device
      delete newDevice;
    }

    mData.mNewDevices.clear();
    mData.mState = State::Idle;
    mSecondsSinceRefresh = 0;

    for(UIDevice& enabledDevice : gEnabledDevices)
      enabledDevice.SetRefreshing(false);

    #ifdef QUEUE_MESSAGE_DEBUG
    printf("refresh: applied\n");
    #endif
  }
  else if (mData.mState == State::Idle)
  {
    if (++mSecondsSinceRefresh >= 10.0f)
    {
      mSecondsSinceRefresh = 0;
      _Queue();

      applyRefresh = true;
    }
  }

  return applyRefresh;
}
